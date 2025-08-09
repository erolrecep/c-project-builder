# Testing Progress Log

Use this document to track end-to-end and regression testing of C Project Builder (CPB).

- Date format: YYYY-MM-DD (e.g., 2025-07-14)
- Testing device: OS / CPU / RAM / Compiler versions (brief)
- Result values: PASS | FAIL | SKIPPED | BLOCKED | FLAKY

## Test Runs

| Rank | test name | date of testing | testing_device | result |
|---:|---|---|---|---|
| 1 | Smoke: cpb help | 2025-08-09 | macOS 15.6, Apple M3 Max, 36GB, Apple clang 17 | PASS |
| 2 | Create & build: sdl3,image-processing,data-science | 2025-08-09 | macOS 15.6, Apple M3 Max, 36GB, Apple clang 17 (shim sdl3-config) | PASS |
| 3 | Create & build: sdl3 (Sdl3Only) | 2025-08-09 | macOS 15.6, Apple M3 Max, 36GB, Apple clang 17 | PASS |
| 4 | Create & build: image-processing (ImgProcOnly) | 2025-08-09 | macOS 15.6, Apple M3 Max, 36GB, Apple clang 17 | PASS |
| 5 | Create: data-science (DataSciOnly) | 2025-08-09 | macOS 15.6, Apple M3 Max, 36GB, Apple clang 17 | BLOCKED (GSL missing) |
| 6 | Create & build: data-science (DataSciOnly4) | 2025-08-09 | macOS 15.6, Apple M3 Max, 36GB, Apple gcc-14, pkg-config=/opt/homebrew/bin/pkg-config | PASS |

## Tips
- Update Rank by priority or execution order.
- Keep "testing_device" concise (e.g., "macOS 14, M2 Pro, 16GB, gcc-14").
- If FAIL/FLAKY, add a short note below the table with a reference to the Rank.

## Notes
- Single-template and multi-template project creation and builds were tested and are working on macOS 15.6 (Apple M3 Max).
- Multi-template verified: sdl3,image-processing,data-science — PASS (pkg_config_path and gnuplot_path configured; libcsv detected via headers/libs if pkg-config missing).
- Single-template verified: sdl3 — PASS; image-processing — PASS; data-science — PASS after configuration (GSL, libcsv, gnuplot available).
- README and CLI help updated to clarify multi-template demo behavior (primary template demo is generated into src/main.c).
- Installer now places shared assets under ~/.local/share/cpb/{src,include,test}.


## ToDo List

Plain-English test cases to execute and track. Check off as you complete them.

### Installation
- Verify make help shows install targets (install, install-user, uninstall, uninstall-user)
- Install to user dir with make install-user; confirm cpb in ~/.local/bin and data files in ~/.local/share/cpb
- Add ~/.local/bin to PATH if needed and confirm cpb help works globally
- System-wide install with sudo make install; confirm cpb in /usr/local/bin and data in /usr/local/share/cpb
- Uninstall both variants and ensure binaries/data are removed

### Basic CLI and Smoke Tests
- cpb help exits 0 and lists multi-template and config commands
- cpb config show exits 0 and displays defaults
- cpb config path shows config.ini and cpb.log locations
- cpb config log shows recent entries after a couple commands

### Project Creation (Single Template)
- Create basic project; build (make) and run ./build/<name>
- Create sdl2 project; ensure Makefile includes sdl2-config flags; build if SDL2 present
- Create data-science project; Makefile includes GSL/gnuplot flags
- Create hpc project; Makefile includes -fopenmp and MPI compiler; note CUDA marker if applicable

### Project Creation (Multi-Template)
- Create project with --template=basic,openmp and verify Makefile has -fopenmp
- Create project with --templates=openmp,mpi and verify mpicc is used; build if environment supports it
- Create project with sdl2,image-processing; verify STB files are copied and SDL2 flags present
- Create project with computer-vision,data-science; verify combined flags and README features
- Negative: Attempt sdl2,sdl3 combo and confirm friendly error message

### Makefile Generation and Update
- Add a library (cpb add library utils) and verify sources are picked up by make
- Add a test file (general and library-specific) and verify it compiles/links
- Run cpb update makefile and confirm regenerated Makefile reflects changes

### Test Framework
- Confirm Unity framework is copied into test/test-framework in generated projects
- Add a sample test and run make test; verify test results output

### Configuration Behavior
- cpb config set min_gcc_version 12 and verify enforcement in validate_openmp_compiler
- Change gnuplot_path and confirm data-science template respects it (at least path check)
- cpb config init resets to defaults

### Logging Behavior
- Ensure cpb.log contains entries for command start, success/failure, and key steps
- Trigger a known failure (e.g., create MPI project without MPI) and verify error is logged

### Error Handling & UX
- Unknown command prints help and exits non-zero
- Missing project name for create shows usage
- Invalid template name shows clear error
- Attempt project create into existing directory shows clear error

### Cross-Environment Notes
- Record which tests are SKIPPED due to missing dependencies (SDL2/MPI/CUDA) on the device
- If OpenMP unsupported with clang, document workaround (install gcc via Homebrew on macOS)
