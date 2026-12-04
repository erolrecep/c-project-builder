/**
 * @file test_cpb_unit.c
 * @brief ASan/UBSan Unit Tests for CPB v2.0 (using RCRE test_framework.h)
 */

#include "cpb.h"
#include "test_framework.h"

#include <unistd.h>

static void test_name_and_identifier_validation(void) {
    ASSERT_TRUE(cpb_is_valid_project_name("MyApp"));
    ASSERT_TRUE(cpb_is_valid_project_name("data-science_v2.0"));
    ASSERT_FALSE(cpb_is_valid_project_name(""));
    ASSERT_FALSE(cpb_is_valid_project_name("."));
    ASSERT_FALSE(cpb_is_valid_project_name(".."));
    ASSERT_FALSE(cpb_is_valid_project_name("../escape"));
    ASSERT_FALSE(cpb_is_valid_project_name("foo/bar"));
    ASSERT_FALSE(cpb_is_valid_project_name("has space"));
    ASSERT_FALSE(cpb_is_valid_project_name("bad;rm"));
    ASSERT_FALSE(cpb_is_valid_project_name("-leading-dash"));

    ASSERT_TRUE(cpb_is_valid_c_identifier("math_utils"));
    ASSERT_TRUE(cpb_is_valid_c_identifier("_internal2"));
    ASSERT_FALSE(cpb_is_valid_c_identifier(""));
    ASSERT_FALSE(cpb_is_valid_c_identifier("123bad"));
    ASSERT_FALSE(cpb_is_valid_c_identifier("my-lib"));
    ASSERT_FALSE(cpb_is_valid_c_identifier("a/b"));
}

static void test_template_parsing_and_compatibility(void) {
    template_set_t set = {0};
    ASSERT_INT_EQ(0, parse_template_list("data-science, image-processing, data-science", &set));
    ASSERT_INT_EQ(2, set.count);
    ASSERT_TRUE(has_template(&set, TEMPLATE_DATA_SCIENCE));
    ASSERT_TRUE(has_template(&set, TEMPLATE_IMAGE_PROCESSING));
    ASSERT_INT_EQ(0, validate_template_compatibility(&set, CPB_STD_C23));
    ASSERT_INT_EQ(1, validate_template_compatibility(&set, CPB_STD_C99));

    template_set_t conflict = {0};
    ASSERT_INT_EQ(0, parse_template_list("sdl2,sdl3", &conflict));
    ASSERT_INT_EQ(1, validate_template_compatibility(&conflict, CPB_STD_C23));

    template_set_t bad = {0};
    ASSERT_INT_EQ(1, parse_template_list("nonexistent_template", &bad));
    ASSERT_INT_EQ(1, parse_template_list("basic,,rcre", &bad));
}

static void test_profile_resolution(void) {
    cpb_project_spec_t spec = {0};
    spec.templates.templates[0] = TEMPLATE_BASIC;
    spec.templates.count = 1;
    ASSERT_INT_EQ(CPB_RCRE_PROFILE_NONE, cpb_resolve_rcre_profile(&spec));

    spec.templates.templates[0] = TEMPLATE_RCRE;
    ASSERT_INT_EQ(CPB_RCRE_PROFILE_CORE, cpb_resolve_rcre_profile(&spec));

    spec.templates.templates[0] = TEMPLATE_IMAGE_PROCESSING;
    ASSERT_INT_EQ(CPB_RCRE_PROFILE_CV, cpb_resolve_rcre_profile(&spec));

    spec.templates.templates[0] = TEMPLATE_DATA_SCIENCE;
    ASSERT_INT_EQ(CPB_RCRE_PROFILE_DS, cpb_resolve_rcre_profile(&spec));

    /* Combining DS + CV auto-promotes to FULL */
    spec.templates.templates[1] = TEMPLATE_IMAGE_PROCESSING;
    spec.templates.count = 2;
    ASSERT_INT_EQ(CPB_RCRE_PROFILE_FULL, cpb_resolve_rcre_profile(&spec));

    /* Explicit override cannot downgrade below required profile */
    spec.rcre_profile = CPB_RCRE_PROFILE_CORE;
    spec.profile_explicit = true;
    ASSERT_INT_EQ(CPB_RCRE_PROFILE_FULL, cpb_resolve_rcre_profile(&spec));
}

static void test_config_roundtrip(void) {
    char tmp_dir[] = "/tmp/cpb_unit_cfg_XXXXXX";
    ASSERT_NOT_NULL(mkdtemp(tmp_dir));

    RCRE_STRBUF_STACK(cfg_path, MAX_PATH_LEN);
    ASSERT_TRUE(rcre_strbuf_fmt(&cfg_path, "%s/nested/config.ini", tmp_dir));

    cpb_config_t wcfg;
    ASSERT_INT_EQ(0, init_default_config(&wcfg));
    wcfg.min_gcc_version = 14;
    wcfg.verbose_output = true;
    wcfg.skip_validation = true;
    wcfg.default_rcre_mode = CPB_RCRE_MODE_SYSTEM;
    wcfg.default_test_fw = CPB_TEST_UNITY;
    ASSERT_TRUE(rcre_cstr_copy_bounded(wcfg.rcre_prefix, sizeof(wcfg.rcre_prefix), RCRE_STR("/opt/rcre")));

    ASSERT_INT_EQ(0, save_config_to_path(&wcfg, rcre_strbuf_cstr(&cfg_path)));

    cpb_config_t rcfg;
    ASSERT_INT_EQ(0, init_default_config(&rcfg));
    ASSERT_INT_EQ(0, load_config_from_path(&rcfg, rcre_strbuf_cstr(&cfg_path)));

    ASSERT_INT_EQ(14, rcfg.min_gcc_version);
    ASSERT_TRUE(rcfg.verbose_output);
    ASSERT_TRUE(rcfg.skip_validation);
    ASSERT_INT_EQ(CPB_RCRE_MODE_SYSTEM, rcfg.default_rcre_mode);
    ASSERT_INT_EQ(CPB_TEST_UNITY, rcfg.default_test_fw);
    ASSERT_STR_EQ("/opt/rcre", rcfg.rcre_prefix);
    ASSERT_TRUE(rcfg.gcc_paths_count >= 4);

    ASSERT_INT_EQ(0, cpb_remove_tree(tmp_dir));
}

static void test_manifest_and_makefile_generation(void) {
    char tmp_dir[] = "/tmp/cpb_unit_mf_XXXXXX";
    ASSERT_NOT_NULL(mkdtemp(tmp_dir));

    cpb_project_spec_t spec = {0};
    ASSERT_TRUE(rcre_cstr_copy_bounded(spec.name, sizeof(spec.name), RCRE_STR("SciVision")));
    ASSERT_INT_EQ(0, parse_template_list("data-science,image-processing", &spec.templates));
    spec.rcre_mode = CPB_RCRE_MODE_SYSTEM;
    spec.test_fw = CPB_TEST_UNITY;
    spec.c_std = CPB_STD_C23;

    ASSERT_INT_EQ(0, cpb_write_manifest(tmp_dir, &spec));

    cpb_project_spec_t loaded = {0};
    ASSERT_INT_EQ(0, cpb_read_manifest(tmp_dir, &loaded));
    ASSERT_STR_EQ("SciVision", loaded.name);
    ASSERT_INT_EQ(2, loaded.templates.count);
    ASSERT_INT_EQ(CPB_RCRE_MODE_SYSTEM, loaded.rcre_mode);
    ASSERT_INT_EQ(CPB_RCRE_PROFILE_FULL, loaded.rcre_profile);
    ASSERT_INT_EQ(CPB_TEST_UNITY, loaded.test_fw);

    ASSERT_INT_EQ(0, generate_project_makefile(tmp_dir, &loaded));

    RCRE_Arena* arena = rcre_arena_create(64 * 1024);
    ASSERT_NOT_NULL(arena);
    RCRE_STRBUF_STACK(mf_path, MAX_PATH_LEN);
    ASSERT_TRUE(rcre_strbuf_fmt(&mf_path, "%s/Makefile", tmp_dir));

    RCRE_Slice mf = {0};
    ASSERT_INT_EQ(0, cpb_read_file(arena, rcre_strbuf_cstr(&mf_path), &mf));
    ASSERT_TRUE(rcre_slice_contains(mf, RCRE_STR("# Templates: data-science,image-processing\n")));
    ASSERT_TRUE(rcre_slice_contains(mf, RCRE_STR(".DEFAULT_GOAL := all")));
    ASSERT_TRUE(rcre_slice_contains(mf, RCRE_STR("CFLAGS = -std=c2x")));
    ASSERT_TRUE(rcre_slice_contains(mf, RCRE_STR("RCRE_CFLAGS :=")));
    ASSERT_TRUE(rcre_slice_contains(mf, RCRE_STR("UNITY_SRC =")));
    ASSERT_TRUE(rcre_slice_contains(mf, RCRE_STR("-fsanitize=address,undefined")));
    ASSERT_FALSE(rcre_slice_contains(mf, RCRE_STR(".PHONY: all clean test#")));

    rcre_arena_destroy(arena);
    ASSERT_INT_EQ(0, cpb_remove_tree(tmp_dir));
}

static void test_rcre_slice_formatting(void) {
    RCRE_Arena* arena = rcre_arena_create(16 * 1024);
    ASSERT_NOT_NULL(arena);

    /* Sub-slice is intentionally NOT NUL-terminated at its end */
    RCRE_Slice full = RCRE_STR("prefix:alpha,beta:suffix");
    RCRE_Slice sub  = rcre_slice_sub(full, 7, 17);
    RCRE_Slice empty = RCRE_STR("");

    RCRE_StrBuilder sb = rcre_sb_init(arena, 128);
    ASSERT_TRUE(rcre_sb_append_fmt(&sb, "[" RCRE_STR_FMT "|" RCRE_STR_FMT "]",
                                   RCRE_STR_ARG(sub), RCRE_STR_ARG(empty)));
    ASSERT_TRUE(rcre_slice_eq(rcre_sb_to_slice(&sb), RCRE_STR("[alpha,beta|]")));

    RCRE_STRBUF_STACK(buf, 64);
    ASSERT_TRUE(rcre_strbuf_fmt(&buf, "tpl=" RCRE_STR_FMT, RCRE_STR_ARG(sub)));
    ASSERT_STR_EQ("tpl=alpha,beta", rcre_strbuf_cstr(&buf));

    rcre_arena_destroy(arena);
}

int main(void) {
    rcre_hal_init();
    test_suite_begin("CPB v2.0 Core Unit Tests (ASan/UBSan)");
    TEST_RUN(test_name_and_identifier_validation);
    TEST_RUN(test_template_parsing_and_compatibility);
    TEST_RUN(test_profile_resolution);
    TEST_RUN(test_config_roundtrip);
    TEST_RUN(test_manifest_and_makefile_generation);
    TEST_RUN(test_rcre_slice_formatting);
    return test_suite_report();
}
