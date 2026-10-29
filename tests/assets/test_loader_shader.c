#include "assets/test_loader_shader.h"
#include <stddef.h>
#include <string.h>
#include "assets/loader_shader.h"
#include "assets/test_loader_shader_defs.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "memory/memory_defs.h"
#include "memory/tracking_allocator.h"

static void test_loader_shader_nominal_and_leak(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    uint8_t buffer[TEST_SHDR_TOTAL_BYTES];
    memset(buffer, (int)TEST_SHDR_BYTE_VAL, sizeof(buffer));

    uint32_t magic = SHADER_HEADER_MAGIC;
    uint32_t stage = SHADER_STAGE_VERTEX;
    uint32_t format = SHADER_FORMAT_SPIRV;

    memcpy(&buffer[SHADER_OFFSET_MAGIC], &magic, sizeof(uint32_t));
    memcpy(&buffer[SHADER_OFFSET_STAGE], &stage, sizeof(uint32_t));
    memcpy(&buffer[SHADER_OFFSET_FORMAT], &format, sizeof(uint32_t));
    strncpy((char *)&buffer[SHADER_OFFSET_ENTRY], TEST_SHDR_ENTRY, SHADER_ENTRY_MAX_LEN);

    void *asset_data = NULL;
    TEST_CHECK_OK(ctx, loader_shader_load(tracked, buffer, sizeof(buffer), &asset_data));
    TEST_CHECK_TRUE(ctx, asset_data != NULL);

    AssetShader *shader = (AssetShader *)asset_data;
    TEST_CHECK_U32_EQ(ctx, shader->stage, SHADER_STAGE_VERTEX);
    TEST_CHECK_U32_EQ(ctx, shader->format, SHADER_FORMAT_SPIRV);
    TEST_CHECK_U64_EQ(ctx, (uint64_t)shader->bytecode_size, (uint64_t)TEST_SHDR_BYTECODE_SIZE);
    TEST_CHECK_TRUE(ctx, strcmp(shader->entry_point, TEST_SHDR_ENTRY) == 0);
    TEST_CHECK_TRUE(ctx, shader->bytecode != NULL);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)shader->bytecode[SHADER_INDEX_ZERO], TEST_SHDR_BYTE_VAL);

    TEST_CHECK_OK(ctx, loader_shader_unload(tracked, asset_data));
    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static void test_loader_shader_corrupt_and_guards(TestCaseContext *ctx)
{
    TrackingAllocator tracker = {0};
    Allocator *tracked = NULL;
    TEST_CHECK_OK(ctx, tracking_allocator_init(&tracker, ctx->allocator, &tracked));

    AssetLoaderVTable vtable = {0};
    TEST_CHECK_OK(ctx, loader_shader_create_vtable(&vtable));
    TEST_CHECK_TRUE(ctx, vtable.asset_type == ASSET_TYPE_SHADER);
    TEST_CHECK_TRUE(ctx, loader_shader_can_hot_reload());

    uint8_t buffer[TEST_SHDR_TOTAL_BYTES];
    memset(buffer, (int)TEST_SHDR_BYTE_VAL, sizeof(buffer));

    uint32_t bad_magic = TEST_SHDR_CORRUPT_MAGIC;
    memcpy(&buffer[SHADER_OFFSET_MAGIC], &bad_magic, sizeof(uint32_t));

    void *dummy = NULL;
    TEST_CHECK_RESULT(ctx, loader_shader_load(tracked, buffer, sizeof(buffer), &dummy), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_RESULT(ctx, loader_shader_load(tracked, buffer, SHADER_OFFSET_FORMAT, &dummy), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);
    TEST_CHECK_RESULT(ctx, loader_shader_load(NULL, buffer, sizeof(buffer), &dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_shader_load(tracked, NULL, sizeof(buffer), &dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_shader_load(tracked, buffer, sizeof(buffer), NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_shader_unload(NULL, dummy), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_shader_unload(tracked, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_shader_create_vtable(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_SIZE_EQ(ctx, tracking_allocator_active_bytes(&tracker), SIZE_ZERO);
}

static const TestCaseDesc LOADER_SHADER_CASES[] = {
    { TEST_LOADER_SHADER_CASE_NOMINAL, test_loader_shader_nominal_and_leak },
    { TEST_LOADER_SHADER_CASE_GUARDS, test_loader_shader_corrupt_and_guards }
};

void test_loader_shader_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_LOADER_SHADER_SUITE_NAME;
    suite.cases = LOADER_SHADER_CASES;
    suite.case_count = sizeof(LOADER_SHADER_CASES) / sizeof(LOADER_SHADER_CASES[0]);
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
