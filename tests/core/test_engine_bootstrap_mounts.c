#include "core/test_engine_bootstrap_mounts.h"
#include "core/core_defs.h"
#include "core/engine_bootstrap_mounts.h"
#include "core/test_engine_bootstrap_mounts_defs.h"
#include "framework/test_assertions.h"
#include "vfs/vfs_backend_os.h"

static void test_isolated_writes(TestCaseContext *context)
{
    EngineBootstrap bootstrap = {0};
    TEST_CHECK_RESULT(context, engine_bootstrap_mount_defaults(NULL, true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, engine_bootstrap_init(&bootstrap, context->allocator, true));
    StringView uri = string_view_from_cstr(TEST_BOOTSTRAP_MOUNTS_URI);
    ByteSpan payload = {(const uint8_t *)TEST_BOOTSTRAP_MOUNTS_PAYLOAD, sizeof(TEST_BOOTSTRAP_MOUNTS_PAYLOAD) - INDEX_STEP};
    TEST_CHECK_OK(context, vfs_context_write_atomic(&bootstrap.vfs, uri, payload));
    VfsEntryStat result = {0};
    TEST_CHECK_OK(context, vfs_context_stat(&bootstrap.vfs, uri, &result));
    TEST_CHECK_TRUE(context, result.exists);
    VfsBackendOs *disk = NULL;
    TEST_CHECK_OK(context, vfs_backend_os_create(context->allocator, string_view_from_cstr(ENGINE_BOOTSTRAP_PATH_SCENES), true, &disk));
    VfsBackend backend = vfs_backend_os_as_backend(disk);
    EngineResult status = vfs_backend_stat(&backend, string_view_from_cstr(TEST_BOOTSTRAP_MOUNTS_RELATIVE), &result);
    TEST_CHECK_TRUE(context, status == ENGINE_RESULT_ERR_NOT_FOUND || !result.exists);
    TEST_CHECK_OK(context, vfs_backend_os_destroy(disk));
    TEST_CHECK_OK(context, engine_bootstrap_cleanup(&bootstrap));
}

static void test_project_root(TestCaseContext *context)
{
    EngineBootstrap bootstrap = {0};
    TEST_CHECK_RESULT(context, engine_bootstrap_mount_project(NULL, string_view_from_cstr(TEST_BOOTSTRAP_PROJECT_ROOT), true), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_OK(context, engine_bootstrap_init_project(&bootstrap, context->allocator, true,
        string_view_from_cstr(TEST_BOOTSTRAP_PROJECT_ROOT)));
    VfsEntryStat result = {0};
    TEST_CHECK_OK(context, vfs_context_stat(&bootstrap.vfs, string_view_from_cstr(TEST_BOOTSTRAP_PROJECT_URI), &result));
    TEST_CHECK_TRUE(context, result.exists);
    TEST_CHECK_OK(context, engine_bootstrap_cleanup(&bootstrap));
}

void test_engine_bootstrap_mounts_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {
        {TEST_BOOTSTRAP_MOUNTS_CASE, test_isolated_writes},
        {TEST_BOOTSTRAP_PROJECT_CASE, test_project_root}
    };
    TestSuiteDesc suite = {TEST_BOOTSTRAP_MOUNTS_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
