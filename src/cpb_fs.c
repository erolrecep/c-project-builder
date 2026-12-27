/**
 * @file cpb_fs.c
 * @brief Safe POSIX Filesystem, Asset Discovery & Input Validation for CPB
 *
 * Uses RCRE_Arena + rcre_str.h (with RCRE_BAN_UNSAFE_CSTR enforced).
 * Zero system() calls: uses mkdir(2), stat(2), access(2), opendir(3), unlink(2).
 */

#include "cpb.h"

#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static char g_exe_dir[MAX_PATH_LEN] = "";

void cpb_set_argv0(const char* argv0) {
    if (!argv0 || argv0[0] == '\0') {
        return;
    }
    char* resolved = realpath(argv0, nullptr);
    if (resolved != nullptr) {
        RCRE_Slice dir = rcre_path_dirname(rcre_slice_from_cstr(resolved));
        (void)rcre_cstr_copy_bounded(g_exe_dir, sizeof(g_exe_dir), dir);
        free(resolved);
        return;
    }
    RCRE_Slice dir = rcre_path_dirname(rcre_slice_from_cstr(argv0));
    if (dir.len > 0) {
        (void)rcre_cstr_copy_bounded(g_exe_dir, sizeof(g_exe_dir), dir);
    }
}

bool cpb_path_exists(const char* path) {
    if (!path || path[0] == '\0') return false;
    struct stat st;
    return stat(path, &st) == 0;
}

bool cpb_is_regular_file(const char* path) {
    if (!path || path[0] == '\0') return false;
    struct stat st;
    return stat(path, &st) == 0 && S_ISREG(st.st_mode);
}

bool cpb_is_directory(const char* path) {
    if (!path || path[0] == '\0') return false;
    struct stat st;
    return stat(path, &st) == 0 && S_ISDIR(st.st_mode);
}

bool cpb_is_executable(const char* path) {
    if (!path || path[0] == '\0') return false;
    return cpb_is_regular_file(path) && access(path, X_OK) == 0;
}

int cpb_mkdir_p(const char* path) {
    if (!path || path[0] == '\0') {
        return 1;
    }
    if (cpb_is_directory(path)) {
        return 0;
    }

    RCRE_Slice p = rcre_slice_from_cstr(path);
    char tmp[MAX_PATH_LEN];
    if (!rcre_cstr_copy_bounded(tmp, sizeof(tmp), p)) {
        return 1;
    }

    size_t len = p.len;
    while (len > 1 && tmp[len - 1] == '/') {
        tmp[--len] = '\0';
    }

    for (size_t i = 1; i < len; i++) {
        if (tmp[i] == '/') {
            tmp[i] = '\0';
            if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
                return 1;
            }
            tmp[i] = '/';
        }
    }

    if (mkdir(tmp, 0755) != 0 && errno != EEXIST) {
        return 1;
    }
    return cpb_is_directory(tmp) ? 0 : 1;
}

int cpb_write_file(const char* path, RCRE_Slice content) {
    if (!path || path[0] == '\0') return 1;
    FILE* f = fopen(path, "wb");
    if (!f) {
        log_error("Failed to open file for writing: %s (%s)", path, strerror(errno));
        return 1;
    }
    if (content.len > 0 && content.data != nullptr) {
        if (fwrite(content.data, 1, content.len, f) != content.len) {
            log_error("Failed to write complete content to: %s", path);
            fclose(f);
            return 1;
        }
    }
    if (fclose(f) != 0) {
        log_error("Failed to close file: %s", path);
        return 1;
    }
    return 0;
}

int cpb_write_cstr(const char* path, const char* content) {
    if (!content) return 1;
    return cpb_write_file(path, rcre_slice_from_cstr(content));
}

int cpb_read_file(RCRE_Arena* arena, const char* path, RCRE_Slice* out_slice) {
    if (!arena || !path || !out_slice) return 1;
    out_slice->data = nullptr;
    out_slice->len = 0;

    struct stat st;
    if (stat(path, &st) != 0 || !S_ISREG(st.st_mode)) {
        return 1;
    }
    if (st.st_size < 0) {
        return 1;
    }

    size_t sz = (size_t)st.st_size;
    FILE* f = fopen(path, "rb");
    if (!f) return 1;

    uint8_t* buf = (uint8_t*)rcre_arena_alloc(arena, sz + 1, 8);
    if (!buf) {
        fclose(f);
        return 1;
    }

    size_t nread = (sz > 0) ? fread(buf, 1, sz, f) : 0;
    fclose(f);
    if (nread != sz) {
        return 1;
    }
    buf[sz] = '\0';
    out_slice->data = buf;
    out_slice->len = sz;
    return 0;
}

int cpb_copy_file(const char* src_path, const char* dst_path) {
    if (!src_path || !dst_path) return 1;

    FILE* in = fopen(src_path, "rb");
    if (!in) return 1;

    FILE* out = fopen(dst_path, "wb");
    if (!out) {
        fclose(in);
        return 1;
    }

    uint8_t chunk[32768];
    size_t nread = 0;
    int rc = 0;
    while ((nread = fread(chunk, 1, sizeof(chunk), in)) > 0) {
        if (fwrite(chunk, 1, nread, out) != nread) {
            rc = 1;
            break;
        }
    }
    if (ferror(in)) {
        rc = 1;
    }

    fclose(in);
    if (fclose(out) != 0) {
        rc = 1;
    }
    return rc;
}

int cpb_remove_tree(const char* path) {
    if (!path || path[0] == '\0') return 1;
    struct stat st;
    if (lstat(path, &st) != 0) {
        return 0;
    }
    if (!S_ISDIR(st.st_mode)) {
        return unlink(path) == 0 ? 0 : 1;
    }

    DIR* dir = opendir(path);
    if (!dir) return 1;

    int rc = 0;
    struct dirent* ent = nullptr;
    while ((ent = readdir(dir)) != nullptr) {
        RCRE_Slice entry = rcre_slice_from_cstr(ent->d_name);
        if (rcre_slice_eq(entry, RCRE_STR(".")) || rcre_slice_eq(entry, RCRE_STR(".."))) {
            continue;
        }
        RCRE_STRBUF_STACK(child, MAX_PATH_LEN);
        if (!rcre_strbuf_fmt(&child, "%s/%s", path, ent->d_name)) {
            rc = 1;
            continue;
        }
        if (cpb_remove_tree(rcre_strbuf_cstr(&child)) != 0) {
            rc = 1;
        }
    }
    closedir(dir);

    if (rmdir(path) != 0) {
        rc = 1;
    }
    return rc;
}

int cpb_count_c_files(const char* dir_path, bool skip_test_framework) {
    if (!dir_path) return 0;
    DIR* dir = opendir(dir_path);
    if (!dir) return 0;

    int count = 0;
    struct dirent* ent = nullptr;
    while ((ent = readdir(dir)) != nullptr) {
        RCRE_Slice entry = rcre_slice_from_cstr(ent->d_name);
        if (entry.len == 0 || entry.data[0] == '.') continue;
        if (skip_test_framework && rcre_slice_eq(entry, RCRE_STR("test-framework"))) continue;

        RCRE_STRBUF_STACK(full, MAX_PATH_LEN);
        if (!rcre_strbuf_fmt(&full, "%s/%s", dir_path, ent->d_name)) continue;

        if (cpb_is_regular_file(rcre_strbuf_cstr(&full))) {
            RCRE_Slice ext = rcre_path_ext(entry);
            if (rcre_slice_eq(ext, RCRE_STR(".c")) || rcre_slice_eq(ext, RCRE_STR(".cu"))) {
                count++;
            }
        }
    }
    closedir(dir);
    return count;
}

bool cpb_is_valid_project_name(const char* name) {
    if (!name) return false;
    RCRE_Slice s = rcre_slice_from_cstr(name);
    if (s.len == 0 || s.len >= MAX_NAME_LEN) return false;
    if (rcre_slice_eq(s, RCRE_STR(".")) || rcre_slice_eq(s, RCRE_STR(".."))) return false;
    if (rcre_slice_contains(s, RCRE_STR(".."))) return false;

    /* Must start with alphanumeric or underscore, no slashes/spaces/shell metachars */
    if (!isalnum(s.data[0]) && s.data[0] != '_') return false;
    for (size_t i = 0; i < s.len; i++) {
        uint8_t c = s.data[i];
        if (!isalnum(c) && c != '_' && c != '-' && c != '.') {
            return false;
        }
    }
    return true;
}

bool cpb_is_valid_c_identifier(const char* name) {
    if (!name) return false;
    RCRE_Slice s = rcre_slice_from_cstr(name);
    if (s.len == 0 || s.len >= MAX_NAME_LEN) return false;
    if (!isalpha(s.data[0]) && s.data[0] != '_') return false;
    for (size_t i = 1; i < s.len; i++) {
        uint8_t c = s.data[i];
        if (!isalnum(c) && c != '_') return false;
    }
    return true;
}

int cpb_resolve_asset_path(const char* rel_path, char* out_path, size_t out_cap) {
    if (!rel_path || !out_path || out_cap == 0) return 1;

    cpb_config_t* cfg = get_global_config();
    const char* home = getenv("HOME");

    RCRE_STRBUF_STACK(candidate, MAX_PATH_LEN);

    /* 1. Configured cpb_data_dir (honors cpb config set cpb_data_dir) */
    if (cfg && cfg->cpb_data_dir[0] != '\0') {
        rcre_strbuf_reset(&candidate);
        if (rcre_strbuf_fmt(&candidate, "%s/%s", cfg->cpb_data_dir, rel_path) &&
            cpb_path_exists(rcre_strbuf_cstr(&candidate))) {
            return rcre_cstr_copy_bounded(out_path, out_cap, rcre_strbuf_as_slice(&candidate)) ? 0 : 1;
        }
    }

    /* 2. Development workspace (./assets/<rel_path>) */
    rcre_strbuf_reset(&candidate);
    if (rcre_strbuf_fmt(&candidate, "./assets/%s", rel_path) &&
        cpb_path_exists(rcre_strbuf_cstr(&candidate))) {
        return rcre_cstr_copy_bounded(out_path, out_cap, rcre_strbuf_as_slice(&candidate)) ? 0 : 1;
    }

    /* 3. Relative to cpb binary directory (e.g. <repo>/build/cpb -> <repo>/assets) */
    if (g_exe_dir[0] != '\0') {
        const char* rel_bases[] = {
            "../assets",
            "assets",
            "../share/cpb"
        };
        for (size_t i = 0; i < sizeof(rel_bases) / sizeof(rel_bases[0]); i++) {
            rcre_strbuf_reset(&candidate);
            if (rcre_strbuf_fmt(&candidate, "%s/%s/%s", g_exe_dir, rel_bases[i], rel_path) &&
                cpb_path_exists(rcre_strbuf_cstr(&candidate))) {
                return rcre_cstr_copy_bounded(out_path, out_cap, rcre_strbuf_as_slice(&candidate)) ? 0 : 1;
            }
        }
    }

    /* 4. User share dir (~/.local/share/cpb/<rel_path>) */
    if (home && home[0] != '\0') {
        rcre_strbuf_reset(&candidate);
        if (rcre_strbuf_fmt(&candidate, "%s/.local/share/cpb/%s", home, rel_path) &&
            cpb_path_exists(rcre_strbuf_cstr(&candidate))) {
            return rcre_cstr_copy_bounded(out_path, out_cap, rcre_strbuf_as_slice(&candidate)) ? 0 : 1;
        }
    }

    /* 5. System install directories */
    const char* sys_bases[] = {
        "/usr/local/share/cpb",
        "/opt/homebrew/share/cpb",
        "/opt/cpb"
    };
    for (size_t i = 0; i < sizeof(sys_bases) / sizeof(sys_bases[0]); i++) {
        rcre_strbuf_reset(&candidate);
        if (rcre_strbuf_fmt(&candidate, "%s/%s", sys_bases[i], rel_path) &&
            cpb_path_exists(rcre_strbuf_cstr(&candidate))) {
            return rcre_cstr_copy_bounded(out_path, out_cap, rcre_strbuf_as_slice(&candidate)) ? 0 : 1;
        }
    }

    return 1;
}
