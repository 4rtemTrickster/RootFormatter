# RootFormatter Project Guide

## 4. Agent Autonomy

**Do not wait for user command to proceed with tasks if instructions allow.**

- Once a plan is approved, execute it autonomously.
- If an error occurs during a background task, attempt to diagnose and fix it immediately.
- If a task is well-defined and requires multiple steps, proceed without asking "should I continue?" at every step.
- If you encounter a blocker that cannot be resolved without user input, only then stop and ask.

## 5. Execution Policy

**Never run processes in the background.**

- All shell commands and tool executions must be synchronous.
- Do not use `run_in_background: true` in `Bash` or any other mechanism to spawn detached processes.
- Wait for the output and completion of every command before proceeding to the next step.

**Don't assume. Don't hide confusion. Surface tradeoffs.**

Before implementing:
- State your assumptions explicitly. If uncertain, ask.
- If multiple interpretations exist, present them - don't pick silently.
- If a simpler approach exists, say so. Push back when warranted.
- If something is unclear, stop. Name what's confusing. Ask.

## 2. Simplicity First

**Minimum code that solves the problem. Nothing speculative.**

- No features beyond what was asked.
- No abstractions for single-use code.
- No "flexibility" or "configurability" that wasn't requested.
- No error handling for impossible scenarios.
- If you write 200 lines and it could be 50, rewrite it.

Ask yourself: "Would a senior engineer say this is overcomplicated?" If yes, simplify.

## 3. Surgical Changes

**Touch only what you must. Clean up only your own mess.**

When editing existing code:
- Don't "improve" adjacent code, comments, or formatting.
- Don't refactor things that aren't broken.
- Match existing style, even if you'd do it differently.
- If you notice unrelated dead code, mention it - don't delete it.

When your changes create orphans:
- Remove imports/variables/functions that YOUR changes made unused.
- Don't remove pre-existing dead code unless asked.

The test: Every changed line should trace directly to the user's request.

For multi-step tasks, state a brief plan:
```
1. [Step] → verify: [check]
2. [Step] → verify: [check]
3. [Step] → verify: [check]
```

Strong success criteria let you loop independently. Weak criteria ("make it work") require constant clarification.

---

**These guidelines are working if:** fewer unnecessary changes in diffs, fewer rewrites due to overcomplication, and clarifying questions come before implementation rather than after mistakes.

---

## Project Overview
RootFormatter is a C++ code formatter tool utilizing `tree-sitter` for parsing. It consists of a core library (`RootFormatterLib`) and a command-line interface (`RootFormatter`).

## Build Instructions
The project uses CMake and `vcpkg` for dependency management.

### Prerequisites
- CMake (3.13+)
- A C++20 compatible compiler
- `vcpkg` installed and integrated

### Build Steps
```bash
# Configure
cmake -B build -S . -G Ninja -DCMAKE_TOOLCHAIN_FILE="vcpkg/scripts/buildsystems/vcpkg.cmake"

# Build
cmake --build build
```

## Project Structure
- `RootFormatter/`: CLI application entry point.
- `RootFormatterLib/`: Core logic for parsing and formatting.
- `RootFormatterTests/`: Unit and integration tests.
- `cmake/`: CMake helper files (e.g., CPM).
- `vcpkg.json`: Dependency manifest.

## Development Commands
- **Build all:** `cmake --build build`
- **Run tests:** `ctest --test-dir build`
- **Run CLI:** `./RootFormatter/bin/RootFormatter [options]` (path may vary depending on generator)

## Coding Standards
- **Language Standard:** C++20
- **Warnings:** Treated as errors (`CMAKE_COMPILE_WARNING_AS_ERROR`)
- **Build System:** CMake
- **Dependency Management:** Transitioning to `vcpkg` only.

## Key Files
- `CMakeLists.txt`: Root build configuration.
- `vcpkg.json`: Project dependencies.
- `RootFormatterLib/src/`: Core source files.
