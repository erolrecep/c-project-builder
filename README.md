# C Project Builder (CPB) v2.0 — RCRE-Powered ISO C23

[![Version](https://img.shields.io/badge/version-2.0.0-blue.svg)](README.md)
[![Language](https://img.shields.io/badge/Language-ISO_C23-00599C.svg)](README.md)
[![Sanitizers](https://img.shields.io/badge/Sanitizers-ASan_%7C_UBSan_Clean-brightgreen.svg)](Makefile)
[![License](https://img.shields.io/badge/License-AGPL_3.0_%2F_Commercial-blue.svg)](LICENSE)

**C Project Builder (CPB) v2.0** is an ISO C23 project scaffolding and build-system generator powered by **RCRE (Recep's Code Run Everywhere)**. It generates zero-external-dependency C23 projects for **Data Science**, **Image Processing**, **Computer Vision**, **NLP**, and **HPC**, alongside classic standalone C templates (`basic`, `openmp`, `mpi`, `sdl2`, `sdl3`, `cuda`).

---

## Key Highlights in v2.0

- **RCRE-Powered CLI Internals:** CPB itself runs on `RCRE_Arena` and `rcre_str.h` (`RCRE_Slice`, `RCRE_StrBuf`, `RCRE_StrBuilder`, `RCRE_SplitIter`) with `#define RCRE_BAN_UNSAFE_CSTR` poisoning legacy `strcpy`/`strncpy`/`strcat`/`sprintf`/`strtok` at compile time, plus zero-`system()` POSIX filesystem & `fork`/`execvp` toolchain probes.
- **Zero-Dependency Data Science & Image Processing:**
  - `data-science`: SIMD CSV ingestion, columnar `RCRE_DataFrame`, Welford descriptive stats, Pearson correlation, PCA, and terminal ANSI heatmaps/histograms/boxplots—with zero GSL/libcsv/gnuplot prerequisites.
  - `image-processing` & `computer-vision`: Built-in PNG/JPEG/BMP/PPM codecs, SIMD Rec.601 grayscale, bilinear resizing, Gaussian blur, Sobel edge detection, and Harris corner keypoints—with zero `stb_image` or `SDL2` prerequisites.
- **Hybrid RCRE Delivery + Fast Incremental Builds:**
  - `--rcre=vendored` *(default)*: Vendors the smallest matching profile (`rcre_core.h`, `rcre_cv.h`, `rcre_ds.h`, or full `rcre.h`) into `include/rcre.h` and isolates `#define RCRE_IMPLEMENTATION` in `src/rcre_impl.c` so edits to `src/main.c` rebuild in **<0.1s**.
  - `--rcre=system`: Links an installed `librcre` via `pkg-config rcre` or `RCRE_HOME` / `rcre_prefix` with zero vendored header copy.
- **ASan/UBSan Per-File Testing (RCRE Default + Optional Unity):**
  - Default `--test=rcre`: Header-only `test_framework.h` with float/double/array tolerance macros (`ASSERT_FLOAT_NEAR`, `ASSERT_DOUBLE_NEAR`, `ASSERT_FLOAT_ARRAY_NEAR`).
  - Opt-in `--test=unity`: Full Unity support with per-file test executables under `build/tests/` (no duplicate `main()` symbol collisions).
- **Manifest-Preserving `cpb update makefile`:** Every generated project stores its templates, RCRE mode/profile, test framework, and C standard in `.cpb.ini` so `cpb update makefile` regenerates cleanly without losing flags or domain targets.

---

## Quick Start

```bash
# Build CPB and run ASan/UBSan unit tests + 9-gate E2E suite
make
make test

# Install for current user (no sudo required)
make install-user
```

### Creating Projects

```bash
# Zero-dependency Data Science (uses tailored rcre_ds.h profile)
cpb create MyAnalytics --template=data-science
cd MyAnalytics && make run && make test

# Zero-dependency Image Processing (uses tailored rcre_cv.h profile)
cpb create ImgLab --template=image-processing
cd ImgLab && make run && make test

# Multi-template Data Science + Image Processing (auto-promotes to full rcre.h)
cpb create HybridLab --template=data-science,image-processing

# Link against system/monorepo librcre.a instead of vendoring headers
cpb config set rcre_prefix /path/to/rcre
cpb create FastLink --template=rcre --rcre=system

# Classic C99 project with opt-in Unity test framework
cpb create LegacyApp --template=basic --std=c99 --test=unity
```

### Extending a Project

```bash
cd MyAnalytics
cpb add library feature_eng
cpb add test-file test_feature_eng --for=feature_eng
cpb update makefile     # Preserves all template flags & targets via .cpb.ini
make test               # Runs every test binary under ASan + UBSan
cpb run                 # Delegates cleanly to 'make run'
```

---

## Available Templates

Run `cpb templates` anytime to view the full catalog:

| Template | RCRE Profile | Highlights |
| :--- | :--- | :--- |
| `basic` | `none` | Minimal ISO C23 (or `--std=c99`) starter |
| `rcre` | `core` | `RCRE_Arena`, 8D `RCRE_Tensor`, SIMD HAL, `rcre_str.h` |
| `data-science` | `ds` | PCG64 RNG, SIMD CSV → `RCRE_DataFrame`, Welford stats, PCA, ANSI vis |
| `image-processing` | `cv` | Built-in PNG/BMP/PPM codecs, Rec.601 grayscale, bilinear resize, Gaussian, Sobel |
| `computer-vision` | `cv` | Harris corner detection + annotated PNG output |
| `nlp` | `full` | Zero-malloc BM25 inverted index & Aho–Corasick scanning |
| `hpc` | `full` | `RCRE_ThreadPool`, MPI loopback/real shim, GPU CPU/CUDA/Metal bridge, F64 HAL |
| `openmp` | `none` | Classic OpenMP shared-memory starter |
| `mpi` | `none` | Classic MPI (`mpicc` / `mpirun`) starter |
| `sdl2` / `sdl3` | `none` | SDL2 / SDL3 graphics starters (`pkg-config`) |
| `cuda` | `none` | NVIDIA CUDA starter (`src/main.cu` + `nvcc`) |

---

## Configuration & RCRE Sync

```bash
cpb config show
cpb config set default_rcre_mode system
cpb config set default_test_fw unity
cpb config set rcre_prefix /path/to/apps/rcre
cpb config set skip_validation true
cpb config set verbose_output true
cpb config path
cpb config log
```

When developing inside the monorepo alongside `apps/rcre`, refresh all four RCRE amalgamation profiles (`core`, `cv`, `ds`, `full`), `test_framework.h`, `LICENSE.RCRE`, and the deterministic version stamp (`assets/rcre/RCRE_VERSION` — records `RCRE_VERSION` and `RCRE_COMMIT` only, with no timestamps) with:

```bash
make sync-rcre         # Sync vendored RCRE profiles & metadata
make sync-rcre-verify  # Sync, clean rebuild, and run unit + E2E test suites
```

The `Makefile` tracks `assets/rcre/rcre_core.h` and `assets/test-frameworks/rcre/test_framework.h` as build prerequisites, so `make sync-rcre && make all` automatically rebuilds CPB and its unit test binary whenever vendored RCRE headers change (no manual `make clean` required).

### Automated RCRE Synchronization (GitHub Actions)

This repository stays automatically aligned with `erolrecep/rcre`:

- **`.github/workflows/ci.yml`** runs `make clean all test` across Ubuntu (`clang`, `gcc`) and macOS (`clang`) on pushes and PRs.
- **`.github/workflows/sync-rcre.yml`** checks out the latest `erolrecep/rcre`, runs `make sync-rcre`, skips cleanly if no functional asset changed, builds `rcre/lib/librcre.a` to verify `--rcre=system` mode, runs the full CPB unit + E2E matrix under both `clang` and `gcc`, and commits/pushes to `main` only when all checks pass. It runs on:
  - **`schedule`** every 6 hours (`cron: '0 */6 * * *'`) — zero secrets required.
  - **`repository_dispatch`** (`event_type: rcre-updated`) — instant trigger on pushes to `erolrecep/rcre`.
  - **`workflow_dispatch`** — manual trigger with optional `rcre_ref` input.
- To enable **instant** push-triggered syncs from `erolrecep/rcre` (via `.github/workflows/notify-cpb.yml`), add a fine-grained PAT named `CPB_DISPATCH_TOKEN` with `Contents: Read and write` permission on `erolrecep/c-project-builder` as a repository secret in `erolrecep/rcre`. Without that secret, the 6-hour scheduled sync still keeps CPB up to date automatically.

---

## Architecture

```
c-project-builder/
├── .github/workflows/           # ci.yml (CI matrix) & sync-rcre.yml (automated RCRE sync)
├── LICENSE                      # GNU AGPL-3.0 / Commercial (aligned with RCRE)
├── Makefile                     # ISO C23 build, ASan/UBSan tests, install, sync-rcre
├── include/cpb.h                # Public API + RCRE_BAN_UNSAFE_CSTR enforcement
├── src/
│   ├── rcre_impl.c              # Isolated RCRE core implementation TU (compiled once)
│   ├── cpb_fs.c                 # Safe POSIX mkdir -p, stat, opendir, asset lookup, validators
│   ├── config.c                 # Wired INI configuration & latched localtime_r logging
│   ├── registry.c               # Declarative template registry & .cpb.ini manifest I/O
│   ├── probes.c                 # fork/execvp + mkstemp toolchain probes (zero system())
│   ├── makefile_gen.c           # Single unified Makefile generator
│   ├── project.c                # Unified create + library/test scaffolding + rollback
│   ├── project_mgmt.c           # cpb run / clean / manifest-preserving update makefile
│   ├── commands.c               # CLI option & subcommand parser
│   └── main.c                   # Entrypoint & help
├── assets/
│   ├── rcre/                    # Amalgamated profiles (rcre_core/cv/ds.h, rcre.h), LICENSE.RCRE, RCRE_VERSION
│   ├── templates/               # Compile-checked starter sources (12 templates)
│   └── test-frameworks/         # RCRE test_framework.h (default) + Unity (--test=unity)
└── tests/
    ├── test_cpb_unit.c          # CPB ASan/UBSan unit tests
    └── run_e2e.sh               # 9-gate end-to-end verification matrix
```

---

## License

C Project Builder (CPB) v2.0 is dual-licensed under the **GNU Affero General Public License v3.0 (AGPL-3.0)** and a **Commercial License**, aligned with RCRE. See [LICENSE](LICENSE) for full terms.
