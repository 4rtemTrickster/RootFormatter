# Runtime DLL deployment - TDD report

## Source

Defect report: "on a fully clean build (all artifacts and folders deleted) the DLLs
are not copied". No plan document was used; the journey below was derived during
this TDD run.

## User journey

As a developer, I want a clean build to produce runnable binaries,
so that I can run the CLI and the test suites without copying DLLs by hand.

## Root cause

vcpkg's applocal deployment (`VCPKG_APPLOCAL_DEPS`, POST_BUILD of every target)
only copies DLLs that live in `vcpkg_installed/<triplet>/[debug/]bin`.
`tree-sitter-cpp` is built from source via `FetchContent` into
`_deps/tree-sitter-cpp-build/tree-sitter-cpp.dll` and is therefore never
deployed. After a clean build `RootFormatter.exe` and `RootFormatterTests.exe`
fail to start with `0xC0000135` (STATUS_DLL_NOT_FOUND).

## Task report

| Step | Command | Result |
|------|---------|--------|
| RED | `RootFormatterIntegrationTests.exe --gtest_filter=*RuntimeDependency*` after removing the manually copied DLL and relinking | FAIL - `Missing runtime dependency next to the CLI: ...\RootFormatter\tree-sitter-cpp.dll`; test exe itself exits with `0xC0000135` when launched without the DLL |
| GREEN | same filter after the fix | PASS |
| Regression | `RootFormatterTests.exe` (clean build) | 428/428 PASS |
| Regression | `RootFormatterIntegrationTests.exe` (clean build) | 18/18 PASS |

The clean build was reproduced by deleting the whole build directory and
reconfiguring:

```cmd
cmake -S . -B out/build/Debug -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_TOOLCHAIN_FILE=Vendor\vcpkg\scripts\buildsystems\vcpkg.cmake
cmake --build out/build/Debug
```

After the fix the clean build deploys `tree-sitter-cpp.dll` next to both
executables.

## Test specification

| # | What is guaranteed | Test | Type | Result | Evidence |
|---|--------------------|------|------|--------|----------|
| 1 | The CLI's shared-library runtime dependency is deployed next to `RootFormatter.exe` | `CliIntegrationEdgeTest.RuntimeDependencyIsDeployedNextToExecutable` (`RootFormatterIntegrationTests/src/CliIntegrationTests.cpp`) | integration | PASS | `--gtest_filter=*RuntimeDependency*`, RED before the fix |
| 2 | Existing formatting behavior is unchanged | `RootFormatterTests.exe` | unit | PASS | 428/428 |
| 3 | Existing CLI behavior is unchanged | `RootFormatterIntegrationTests.exe` | integration | PASS | 18/18 |

## Fix summary

- `cmake/RuntimeDependencies.cmake`: new helper
  `rootformatter_deploy_runtime_dependencies(target ...)` that adds a POST_BUILD
  `copy_if_different` of each shared-library dependency next to an executable
  target (no-op for non-executable targets and for static dependencies);
  included from the root `CMakeLists.txt`.
- `RootFormatter/CMakeLists.txt`, `RootFormatterTests/CMakeLists.txt`: call the
  helper with `tree-sitter-cpp`.
- `RootFormatterIntegrationTests/CMakeLists.txt`: passes
  `ROOTFORMATTER_RUNTIME_DEPENDENCY="$<TARGET_FILE_NAME:tree-sitter-cpp>"` so the
  regression test checks the real artifact name instead of a hardcoded one.

## Known gaps

- The copy is a POST_BUILD step of the executable: if `tree-sitter-cpp.dll` is
  rebuilt without relinking the executable, the deployed copy can be stale.
  In practice the import library changes with the DLL and forces a relink.
- An alternative fix - linking `tree-sitter-cpp` statically - would remove the
  DLL entirely, but it changes how the dependency is configured, so the
  deployment fix was preferred.
