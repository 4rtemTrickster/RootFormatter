# Code Deletion Log

## [2026-12-11] Refactor cleanup session

### Unused Files Deleted
- `RootFormatterLib/src/TS/Types.cpp` - empty translation unit (only included `Types.h`); the TS types are header-only

### Unused Exports / Declarations Removed
- `RootFormatterLib/src/TS/Types.h` - aliases `ParserRef`, `TreeRef` (exact duplicates of `ParserPtr`/`TreePtr`, zero references anywhere)
- `RootFormatterLib/src/Tools/Tools.h` / `Tools.cpp` - `print_tree()` debug helper (zero callers; restorable from git history)
- `RootFormatterLib/src/Cli/CommandLine.h` - `CommandLine::kProgramName` (zero references; `main.cpp` keeps its own local constant)

### Duplicate Code Consolidated
- `RootFormatterLib/src/Formatter/Formatter.cpp` - two identical "preserve original line" blocks (multiline token, preprocessor arg) -> extracted `preserve_line()` helper

### Redundant Includes / Declarations Removed
- `RootFormatterLib/src/Formatter/Formatter.h` - redundant `#include "tree_sitter/api.h"` (already provided by `TS/Types.h`)
- `RootFormatterLib/src/Logger/Logger.h` - redundant `spdlog::logger` forward declaration (`spdlog/logger.h` already included)
- `RootFormatterLib/src/Tools/Tools.cpp` - `<boost/range/algorithm/replace.hpp>` (only used by the removed `print_tree`)

### Remaining (manual review needed)
- `RootFormatterLib/src/Logger/Logger.h` - `LOG_INFO` and `LOG_CRITICAL` macros have no uses; kept to preserve the complete logging macro family
- `RootFormatterLib/CMakeLists.txt` - `Boost::boost` link target is no longer used by any translation unit; left intact because `Boost::program_options` needs Boost anyway and `vcpkg.json` pulls the full `boost` package

### Impact
- Files deleted: 1
- Lines of code removed: ~60
- Dependencies removed: 0 (`vcpkg.json` unchanged)

### Testing
- Clean build (`--clean-first`, warnings-as-errors): PASS
- Unit tests: 90/90 PASS
- Integration tests: 5/5 PASS
- CLI smoke test: formats input correctly, exit code 0

### Rollback
- Pre-cleanup working tree backup: `git update-ref` ref `refs/backup/pre-cleanup` (created from `git stash create`)
