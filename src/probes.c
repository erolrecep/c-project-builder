/**
 * @file probes.c
 * @brief Safe Subprocess-Based Toolchain & Library Probes (Zero system() Injection)
 *
 * Uses fork(2) + execvp(3) + pipe(2) + mkstemp(3) — never invokes /bin/sh with
 * interpolated user strings. Honors skip_validation and configured search paths.
 */

#include "cpb.h"

#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>

int cpb_run_cmd_quiet(const char* const argv[]) {
    if (!argv || !argv[0]) return 1;
    pid_t pid = fork();
    if (pid < 0) return 1;
    if (pid == 0) {
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            dup2(devnull, STDOUT_FILENO);
            dup2(devnull, STDERR_FILENO);
            if (devnull > 2) close(devnull);
        }
        execvp(argv[0], (char* const*)argv);
        _exit(127);
    }
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) return 1;
    return (WIFEXITED(status) && WEXITSTATUS(status) == 0) ? 0 : 1;
}

int cpb_run_cmd_capture_first_line(const char* const argv[], char* out_line, size_t out_cap) {
    if (!argv || !argv[0] || !out_line || out_cap == 0) return 1;
    out_line[0] = '\0';

    int pipefd[2];
    if (pipe(pipefd) != 0) return 1;

    pid_t pid = fork();
    if (pid < 0) {
        close(pipefd[0]);
        close(pipefd[1]);
        return 1;
    }

    if (pid == 0) {
        close(pipefd[0]);
        int devnull = open("/dev/null", O_RDWR);
        if (devnull >= 0) {
            dup2(devnull, STDIN_FILENO);
            dup2(devnull, STDERR_FILENO);
            if (devnull > 2) close(devnull);
        }
        dup2(pipefd[1], STDOUT_FILENO);
        close(pipefd[1]);
        execvp(argv[0], (char* const*)argv);
        _exit(127);
    }

    close(pipefd[1]);
    size_t total = 0;
    while (total + 1 < out_cap) {
        ssize_t n = read(pipefd[0], out_line + total, out_cap - 1 - total);
        if (n <= 0) break;
        total += (size_t)n;
        RCRE_Slice chunk = { .data = (const uint8_t*)out_line, .len = total };
        size_t nl = rcre_slice_find_byte(chunk, '\n');
        if (nl != RCRE_NPOS) {
            total = nl;
            break;
        }
    }
    RCRE_Slice line = { .data = (const uint8_t*)out_line, .len = total };
    size_t cr = rcre_slice_find_byte(line, '\r');
    if (cr != RCRE_NPOS) {
        total = cr;
    }
    out_line[total] = '\0';
    close(pipefd[0]);

    int status = 0;
    if (waitpid(pid, &status, 0) < 0) return 1;
    return (WIFEXITED(status) && WEXITSTATUS(status) == 0) ? 0 : 1;
}

static bool compile_probe_c(const char* compiler, const char* extra_flag, RCRE_Slice code) {
    char src_tmpl[] = "/tmp/cpb_probe_XXXXXX";
    int sfd = mkstemp(src_tmpl);
    if (sfd < 0) return false;

    ssize_t wr = write(sfd, code.data, code.len);
    close(sfd);
    if (wr != (ssize_t)code.len) {
        unlink(src_tmpl);
        return false;
    }

    char out_tmpl[] = "/tmp/cpb_bin_XXXXXX";
    int ofd = mkstemp(out_tmpl);
    if (ofd < 0) {
        unlink(src_tmpl);
        return false;
    }
    close(ofd);

    int rc = 1;
    if (extra_flag && extra_flag[0] != '\0') {
        const char* argv[] = {compiler, "-x", "c", extra_flag, src_tmpl, "-o", out_tmpl, nullptr};
        rc = cpb_run_cmd_quiet(argv);
    } else {
        const char* argv[] = {compiler, "-x", "c", src_tmpl, "-o", out_tmpl, nullptr};
        rc = cpb_run_cmd_quiet(argv);
    }

    unlink(src_tmpl);
    unlink(out_tmpl);
    return rc == 0;
}

static int parse_gcc_major(RCRE_Slice version_line) {
    /* Reject Apple clang masquerading as gcc */
    if (rcre_slice_contains(version_line, RCRE_STR("clang")) ||
        rcre_slice_contains(version_line, RCRE_STR("Apple"))) {
        return -1;
    }
    if (!rcre_slice_contains(version_line, RCRE_STR("gcc")) &&
        !rcre_slice_contains(version_line, RCRE_STR("GCC"))) {
        return -1;
    }

    size_t paren = rcre_slice_find(version_line, RCRE_STR(") "));
    if (paren != RCRE_NPOS) {
        RCRE_Slice rest = rcre_slice_sub(version_line, paren + 2, version_line.len);
        size_t dot = rcre_slice_find(rest, RCRE_STR("."));
        RCRE_Slice maj = (dot != RCRE_NPOS) ? rcre_slice_sub(rest, 0, dot) : rest;
        int64_t v = 0;
        if (rcre_slice_parse_i64(maj, &v) && v > 0 && v < 100) {
            return (int)v;
        }
    }
    return -1;
}

int cpb_probe_gcc(char* out_path, size_t out_cap, int min_version) {
    const char* candidates[] = {
        "gcc-16", "gcc-15", "gcc-14", "gcc-13", "gcc-12", "gcc-11", "gcc-10", "gcc"
    };
    cpb_config_t* cfg = get_global_config();

    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        /* Try configured search directories first, then PATH */
        for (int j = 0; j <= cfg->gcc_paths_count; j++) {
            RCRE_STRBUF_STACK(full, MAX_PATH_LEN);
            if (j < cfg->gcc_paths_count) {
                if (!rcre_strbuf_fmt(&full, "%s/%s", cfg->gcc_paths[j], candidates[i])) continue;
                if (!cpb_is_executable(rcre_strbuf_cstr(&full))) continue;
            } else {
                if (!rcre_strbuf_copy_cstr(&full, candidates[i])) continue;
            }

            char ver_line[256];
            const char* argv[] = {rcre_strbuf_cstr(&full), "--version", nullptr};
            if (cpb_run_cmd_capture_first_line(argv, ver_line, sizeof(ver_line)) == 0) {
                int major = parse_gcc_major(rcre_slice_from_cstr(ver_line));
                if (major >= min_version) {
                    if (out_path && out_cap > 0) {
                        (void)rcre_cstr_copy_bounded(out_path, out_cap, rcre_strbuf_as_slice(&full));
                    }
                    log_info("Detected GCC %d at %s", major, rcre_strbuf_cstr(&full));
                    return major;
                }
            }
        }
    }
    return -1;
}

bool cpb_validate_openmp(void) {
    cpb_config_t* cfg = get_global_config();
    if (cfg->skip_validation) {
        log_warning("Skipping OpenMP compiler validation (skip_validation=true)");
        return true;
    }

    char compiler[MAX_PATH_LEN];
    int ver = cpb_probe_gcc(compiler, sizeof(compiler), cfg->min_gcc_version);
    if (ver >= cfg->min_gcc_version) {
        printf("✓ OpenMP compiler detected: %s (GCC %d)\n", compiler, ver);
        return true;
    }

    printf("Error: OpenMP template requires GCC >= %d (Apple Clang lacks built-in libgomp).\n",
           cfg->min_gcc_version);
    printf("  macOS:  brew install gcc\n");
    printf("  Ubuntu: sudo apt install gcc-13\n");
    printf("  Tip:    cpb config set skip_validation true  (to bypass check)\n");
    return false;
}

int cpb_probe_mpi(char* out_path, size_t out_cap) {
    const char* candidates[] = {"mpicc", "mpiicc", "mpicc.openmpi", "mpicc.mpich"};
    cpb_config_t* cfg = get_global_config();
    const RCRE_Slice mpi_src = RCRE_STR("#include <mpi.h>\nint main(void){MPI_Init(0,0);MPI_Finalize();return 0;}\n");

    for (size_t i = 0; i < sizeof(candidates) / sizeof(candidates[0]); i++) {
        for (int j = 0; j <= cfg->mpi_paths_count; j++) {
            RCRE_STRBUF_STACK(full, MAX_PATH_LEN);
            if (j < cfg->mpi_paths_count) {
                if (!rcre_strbuf_fmt(&full, "%s/%s", cfg->mpi_paths[j], candidates[i])) continue;
                if (!cpb_is_executable(rcre_strbuf_cstr(&full))) continue;
            } else {
                if (!rcre_strbuf_copy_cstr(&full, candidates[i])) continue;
            }

            if (compile_probe_c(rcre_strbuf_cstr(&full), "", mpi_src)) {
                if (out_path && out_cap > 0) {
                    (void)rcre_cstr_copy_bounded(out_path, out_cap, rcre_strbuf_as_slice(&full));
                }
                log_info("Detected MPI compiler at %s", rcre_strbuf_cstr(&full));
                return 1;
            }
        }
    }
    return 0;
}

bool cpb_validate_mpi(void) {
    cpb_config_t* cfg = get_global_config();
    if (cfg->skip_validation) {
        log_warning("Skipping MPI validation (skip_validation=true)");
        return true;
    }

    char compiler[MAX_PATH_LEN];
    if (cpb_probe_mpi(compiler, sizeof(compiler))) {
        printf("✓ MPI compiler detected: %s\n", compiler);
        return true;
    }

    printf("Error: Classic MPI template requires mpicc.\n");
    printf("  macOS:  brew install open-mpi\n");
    printf("  Ubuntu: sudo apt install libopenmpi-dev openmpi-bin\n");
    printf("  Tip:    Use --template=hpc for zero-dependency RCRE MPI loopback + auto-MPI!\n");
    return false;
}

static bool validate_sdl_version(const char* pkg_name,
                                 const char* header_subpath,
                                 const char* lib_stem,
                                 const char inc_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN],
                                 int inc_count,
                                 const char lib_paths[MAX_CONFIG_PATHS][MAX_CONFIG_VALUE_LEN],
                                 int lib_count) {
    cpb_config_t* cfg = get_global_config();
    if (cfg->skip_validation) {
        log_warning("Skipping %s validation (skip_validation=true)", pkg_name);
        return true;
    }

    const char* pkg = cfg->pkg_config_path[0] != '\0' ? cfg->pkg_config_path : "pkg-config";
    const char* pkg_argv[] = {pkg, "--exists", pkg_name, nullptr};
    if (cpb_run_cmd_quiet(pkg_argv) == 0) {
        printf("✓ %s detected via %s\n", pkg_name, pkg);
        return true;
    }

    bool found_h = false;
    bool found_l = false;
    for (int i = 0; i < inc_count; i++) {
        RCRE_STRBUF_STACK(p, MAX_PATH_LEN);
        if (rcre_strbuf_fmt(&p, "%s/%s", inc_paths[i], header_subpath) &&
            cpb_is_regular_file(rcre_strbuf_cstr(&p))) {
            found_h = true;
            break;
        }
    }

    const char* exts[] = {".dylib", ".so", ".a"};
    for (int i = 0; i < lib_count && !found_l; i++) {
        for (size_t e = 0; e < 3; e++) {
            RCRE_STRBUF_STACK(p, MAX_PATH_LEN);
            if (rcre_strbuf_fmt(&p, "%s/%s%s", lib_paths[i], lib_stem, exts[e]) &&
                cpb_path_exists(rcre_strbuf_cstr(&p))) {
                found_l = true;
                break;
            }
        }
    }

    if (found_h && found_l) {
        printf("✓ %s headers and libraries found in configured search paths\n", pkg_name);
        return true;
    }

    printf("Error: %s not found.\n", pkg_name);
    printf("  macOS:  brew install %s\n", pkg_name);
    printf("  Ubuntu: sudo apt install lib%s-dev\n", pkg_name);
    printf("  Tip:    cpb config set skip_validation true  (to bypass check)\n");
    return false;
}

bool cpb_validate_sdl2(void) {
    cpb_config_t* cfg = get_global_config();
    return validate_sdl_version("sdl2", "SDL2/SDL.h", "libSDL2",
                                cfg->sdl2_include_paths, cfg->sdl2_include_paths_count,
                                cfg->sdl2_lib_paths, cfg->sdl2_lib_paths_count);
}

bool cpb_validate_sdl3(void) {
    cpb_config_t* cfg = get_global_config();
    return validate_sdl_version("sdl3", "SDL3/SDL.h", "libSDL3",
                                cfg->sdl3_include_paths, cfg->sdl3_include_paths_count,
                                cfg->sdl3_lib_paths, cfg->sdl3_lib_paths_count);
}

bool cpb_validate_cuda(void) {
    cpb_config_t* cfg = get_global_config();
    if (cfg->skip_validation) {
        log_warning("Skipping CUDA validation (skip_validation=true)");
        return true;
    }

    const char* nvcc_argv[] = {"nvcc", "--version", nullptr};
    if (cpb_run_cmd_quiet(nvcc_argv) == 0) {
        printf("✓ NVIDIA CUDA compiler (nvcc) detected\n");
        return true;
    }

    printf("Error: Classic CUDA template requires nvcc in PATH.\n");
    printf("  Tip: Use --template=hpc for RCRE GPU bridge (CPU oracle + auto-CUDA/Metal)!\n");
    return false;
}

bool cpb_probe_system_rcre(char* out_cflags, size_t cflags_cap, char* out_ldflags, size_t ldflags_cap) {
    cpb_config_t* cfg = get_global_config();
    const char* pkg = cfg->pkg_config_path[0] != '\0' ? cfg->pkg_config_path : "pkg-config";

    const char* exists_argv[] = {pkg, "--exists", "rcre", nullptr};
    if (cpb_run_cmd_quiet(exists_argv) == 0) {
        const char* cf_argv[] = {pkg, "--cflags", "rcre", nullptr};
        const char* ld_argv[] = {pkg, "--libs", "rcre", nullptr};
        if (cpb_run_cmd_capture_first_line(cf_argv, out_cflags, cflags_cap) == 0 &&
            cpb_run_cmd_capture_first_line(ld_argv, out_ldflags, ldflags_cap) == 0) {
            return true;
        }
    }

    /* Fallback: check configured rcre_prefix or sibling ../rcre monorepo */
    const char* env_rcre = getenv("RCRE_HOME");
    const char* prefixes[] = {
        (cfg->rcre_prefix[0] != '\0') ? cfg->rcre_prefix : nullptr,
        (env_rcre && env_rcre[0] != '\0') ? env_rcre : nullptr,
        "/usr/local",
        "/opt/homebrew",
    };

    for (size_t i = 0; i < sizeof(prefixes) / sizeof(prefixes[0]); i++) {
        if (!prefixes[i]) continue;
        RCRE_STRBUF_STACK(hdr, MAX_PATH_LEN);
        RCRE_STRBUF_STACK(liba, MAX_PATH_LEN);
        if (!rcre_strbuf_fmt(&hdr, "%s/include/rcre.h", prefixes[i])) continue;
        if (!rcre_strbuf_fmt(&liba, "%s/lib/librcre.a", prefixes[i])) continue;
        if (cpb_is_regular_file(rcre_strbuf_cstr(&hdr)) && cpb_is_regular_file(rcre_strbuf_cstr(&liba))) {
            RCRE_StrBuf cf = rcre_strbuf_init(out_cflags, cflags_cap);
            RCRE_StrBuf ld = rcre_strbuf_init(out_ldflags, ldflags_cap);
            (void)rcre_strbuf_fmt(&cf, "-I%s/include", prefixes[i]);
            (void)rcre_strbuf_fmt(&ld, "-L%s/lib -lrcre -lm -lpthread", prefixes[i]);
            return true;
        }
    }
    return false;
}
