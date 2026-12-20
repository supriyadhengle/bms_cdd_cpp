# CI/CD build plan (GitHub Actions)

Every push and pull request to `main` runs `.github/workflows/ci.yml`.
Jobs run in parallel on fresh GitHub-hosted machines; the run is green only if
every job passes.

## Jobs running today

| # | Job | Runs on | What it does | Fails when |
| --- | --- | --- | --- | --- |
| 1 | `build-test (gcc / clang, Debug / Release)` | ubuntu-24.04, 4 combinations | Configure, build with `-Werror`, run all unit tests with CTest | Compile error, warning, or failing test |
| 2 | `build-test-macos` | macos-latest | Same with Apple clang, matching your Mac | Same as above |
| 3 | `format` | ubuntu-24.04 | `clang-format --dry-run --Werror` on all sources | Any file not formatted |
| 4 | `clang-tidy` | ubuntu-24.04 | Static checks from `.clang-tidy` on `src/`, `sim/`, `app/` | Any clang-tidy finding |
| 5 | `cppcheck` | ubuntu-24.04 | Second static analyser | Any warning / style finding |
| 6 | `sanitizers` | ubuntu-24.04 | Tests built with AddressSanitizer + UndefinedBehaviorSanitizer | Memory error or undefined behaviour |
| 7 | `coverage` | ubuntu-24.04 | Tests with `--coverage`, lcov HTML report as artifact | Tests fail (report is informational) |
| 8 | `docs` | ubuntu-24.04 | Doxygen HTML as artifact; any undocumented function fails | Doxygen warning |
| 9 | `cross-arm` | ubuntu-24.04 | Builds production code for Cortex-M4 with arm-none-eabi-gcc, prints size | Code does not compile for the MCU |

Download artifacts (coverage report, API docs) from the run page: Actions tab, click a run,
scroll to **Artifacts**.

## Planned additions (roadmap)

| When | Addition |
| --- | --- |
| Day 47 | `release.yml`: on a `v*` tag, build and attach a zip of headers and libraries to a GitHub Release |
| Day 48 | Stricter clang-tidy (`cppcoreguidelines-*` without exclusions), MISRA deviation report |
| Later | Branch protection: `main` requires all jobs green before merge |
| Later | Coverage threshold gate (fail under 90 % lines) |

## Running the same checks on your Mac

| CI job | Local command |
| --- | --- |
| build-test | `cmake --preset debug && cmake --build --preset debug && ctest --preset debug` |
| format | `brew install clang-format` then `clang-format -i $(git ls-files '*.cpp' '*.hpp' '*.c' '*.h')` |
| clang-tidy | `brew install llvm`, then `$(brew --prefix llvm)/bin/run-clang-tidy -p build/debug src sim app` |
| sanitizers | `cmake --preset asan && cmake --build --preset asan && ctest --preset asan` |
| docs | `brew install doxygen` then `doxygen Doxyfile`, open `docs/html/index.html` |
