#include "audio/test_audio_clip_convert.h"
#include <math.h>
#include "audio/audio_clip_convert.h"
#include "audio/test_audio_clip_convert_defs.h"
#include "core/core_defs.h"
#include "fixtures/fixture_memory.h"
#include "framework/test_assertions.h"

static void test_conversion(TestCaseContext *context)
{
    float samples[TEST_CONVERT_FRAMES * U32_TWO] = {0};
    for (size_t index = INDEX_FIRST; index < TEST_CONVERT_FRAMES * U32_TWO; index += INDEX_STEP) {
        samples[index] = TEST_CONVERT_SAMPLE;
    }
    AudioClipSource source = {samples, TEST_CONVERT_FRAMES * U32_TWO, U32_TWO, TEST_CONVERT_SOURCE_RATE};
    AudioMonoClip clip = {0};
    TEST_CHECK_OK(context, audio_clip_convert_create(context->allocator, &source, TEST_CONVERT_TARGET_RATE, &clip));
    TEST_CHECK_U64_EQ(context, clip.sample_count, TEST_CONVERT_OUTPUT_COUNT);
    TEST_CHECK_FLOAT_NEAR(context, clip.samples[INDEX_FIRST], TEST_CONVERT_SAMPLE, FLOAT_ZERO);
    TEST_CHECK_FLOAT_NEAR(context, clip.samples[clip.sample_count - SIZE_ONE], TEST_CONVERT_SAMPLE, FLOAT_ZERO);
    audio_clip_convert_destroy(context->allocator, &clip);
    TEST_CHECK_TRUE(context, clip.samples == NULL);
    TEST_CHECK_RESULT(context, audio_clip_convert_create(NULL, &source, TEST_CONVERT_TARGET_RATE, &clip), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, audio_clip_convert_create(context->allocator, NULL, TEST_CONVERT_TARGET_RATE, &clip), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, audio_clip_convert_create(context->allocator, &source, U32_ZERO, &clip), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(context, audio_clip_convert_create(context->allocator, &source, TEST_CONVERT_TARGET_RATE, NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    samples[INDEX_FIRST] = NAN;
    TEST_CHECK_RESULT(context, audio_clip_convert_create(context->allocator, &source, TEST_CONVERT_TARGET_RATE, &clip), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    audio_clip_convert_destroy(context->allocator, &clip);
    audio_clip_convert_destroy(NULL, NULL);
}

static EngineResult convert_oom(Allocator *allocator, void *user_data)
{
    (void)user_data;
    const float samples[] = {TEST_CONVERT_SAMPLE};
    AudioClipSource source = {samples, SIZE_ONE, U32_ONE, TEST_CONVERT_SOURCE_RATE};
    AudioMonoClip clip = {0};
    EngineResult status = audio_clip_convert_create(allocator, &source, TEST_CONVERT_TARGET_RATE, &clip);
    audio_clip_convert_destroy(allocator, &clip);
    return status;
}

static void test_oom(TestCaseContext *context)
{
    fixture_memory_run_oom_sweep(context, convert_oom, NULL, TEST_CONVERT_OOM_COUNT);
}

void test_audio_clip_convert_register_suite(TestRunner *runner)
{
    static const TestCaseDesc cases[] = {{TEST_CONVERT_CASE, test_conversion}, {TEST_CONVERT_OOM, test_oom}};
    TestSuiteDesc suite = {TEST_CONVERT_SUITE, cases, sizeof(cases) / sizeof(cases[INDEX_FIRST])};
    engine_result_ignore(test_runner_register_suite(runner, &suite));
}
