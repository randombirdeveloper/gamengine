#include "assets/test_loader_audio_wav.h"
#include <string.h>
#include "assets/loader_audio_wav.h"
#include "assets/test_loader_audio_wav_defs.h"
#include "framework/test_assertions.h"
#include "memory/failing_allocator.h"

static void build_test_wav(uint8_t *buf, size_t buf_len)
{
    memset(buf, 0, buf_len);
    buf[0] = 'R'; buf[1] = 'I'; buf[2] = 'F'; buf[3] = 'F';
    uint32_t chunk_size = (uint32_t)(buf_len - 8U);
    memcpy(&buf[4], &chunk_size, sizeof(uint32_t));
    buf[8] = 'W'; buf[9] = 'A'; buf[10] = 'V'; buf[11] = 'E';
    buf[12] = 'f'; buf[13] = 'm'; buf[14] = 't'; buf[15] = ' ';
    uint32_t fmt_size = 16U;
    memcpy(&buf[16], &fmt_size, sizeof(uint32_t));
    uint16_t format = 1U;
    memcpy(&buf[20], &format, sizeof(uint16_t));
    uint16_t channels = TEST_WAV_CHANNELS;
    memcpy(&buf[22], &channels, sizeof(uint16_t));
    uint32_t rate = TEST_WAV_SAMPLE_RATE;
    memcpy(&buf[24], &rate, sizeof(uint32_t));
    uint32_t byte_rate = rate * channels * 2U;
    memcpy(&buf[28], &byte_rate, sizeof(uint32_t));
    uint16_t align = channels * 2U;
    memcpy(&buf[32], &align, sizeof(uint16_t));
    uint16_t bits = TEST_WAV_BITS;
    memcpy(&buf[34], &bits, sizeof(uint16_t));
    buf[36] = 'd'; buf[37] = 'a'; buf[38] = 't'; buf[39] = 'a';
    uint32_t data_size = TEST_WAV_DATA_BYTES;
    memcpy(&buf[40], &data_size, sizeof(uint32_t));

    int16_t *samples = (int16_t *)&buf[44];
    for (size_t i = 0U; i < TEST_WAV_TOTAL_SAMPLES; ++i) {
        samples[i] = (i % 2U == 0U) ? 16384 : -16384;
    }
}

static void test_wav_load_pcm_16bit_and_unload(TestCaseContext *ctx)
{
    uint8_t wav_bytes[TEST_WAV_FILE_BYTES];
    build_test_wav(wav_bytes, sizeof(wav_bytes));

    AssetLoaderVTable vtable;
    EngineResult res = loader_audio_wav_create_vtable(&vtable);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_U32_EQ(ctx, vtable.asset_type, ASSET_TYPE_AUDIO_WAV);
    TEST_CHECK_TRUE(ctx, vtable.can_hot_reload());

    void *asset_data = NULL;
    res = vtable.load_from_bytes(ctx->allocator, wav_bytes, sizeof(wav_bytes), &asset_data);
    TEST_CHECK_OK(ctx, res);
    TEST_CHECK_NOT_NULL(ctx, asset_data);

    AssetAudioWav *wav = (AssetAudioWav *)asset_data;
    TEST_CHECK_U32_EQ(ctx, wav->sample_rate, TEST_WAV_SAMPLE_RATE);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)wav->channel_count, TEST_WAV_CHANNELS);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)wav->bits_per_sample, TEST_WAV_BITS);
    TEST_CHECK_U32_EQ(ctx, (uint32_t)wav->total_samples, TEST_WAV_TOTAL_SAMPLES);
    TEST_CHECK_U32_EQ(ctx, wav->frame_count, TEST_WAV_FRAME_COUNT);
    TEST_CHECK_NOT_NULL(ctx, wav->samples_interleaved_f32);
    TEST_CHECK_TRUE(ctx, wav->samples_interleaved_f32[0] > 0.49f && wav->samples_interleaved_f32[0] < 0.51f);
    TEST_CHECK_TRUE(ctx, wav->samples_interleaved_f32[1] < -0.49f && wav->samples_interleaved_f32[1] > -0.51f);

    res = vtable.unload_resource(ctx->allocator, asset_data);
    TEST_CHECK_OK(ctx, res);
}

static void test_wav_corrupt_headers_and_oom(TestCaseContext *ctx)
{
    uint8_t wav_bytes[TEST_WAV_FILE_BYTES];
    build_test_wav(wav_bytes, sizeof(wav_bytes));

    void *data = NULL;
    TEST_CHECK_RESULT(ctx, loader_audio_wav_load(NULL, wav_bytes, sizeof(wav_bytes), &data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_audio_wav_load(ctx->allocator, NULL, sizeof(wav_bytes), &data), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, loader_audio_wav_load(ctx->allocator, wav_bytes, 10U, &data), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    uint8_t bad_magic[TEST_WAV_FILE_BYTES];
    memcpy(bad_magic, wav_bytes, sizeof(bad_magic));
    bad_magic[0] = 'N';
    TEST_CHECK_RESULT(ctx, loader_audio_wav_load(ctx->allocator, bad_magic, sizeof(bad_magic), &data), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    bad_magic[0] = 'R';
    bad_magic[8] = 'N';
    TEST_CHECK_RESULT(ctx, loader_audio_wav_load(ctx->allocator, bad_magic, sizeof(bad_magic), &data), ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT);

    FailingAllocator failer;
    Allocator *fail_alloc = NULL;
    TEST_CHECK_OK(ctx, failing_allocator_init(&failer, ctx->allocator, 1U, false, &fail_alloc));
    EngineResult fail_res = loader_audio_wav_load(fail_alloc, wav_bytes, sizeof(wav_bytes), &data);
    TEST_CHECK_RESULT(ctx, fail_res, ENGINE_RESULT_ERR_OUT_OF_MEMORY);
}

static const TestCaseDesc WAV_TEST_CASES[] = {
    { TEST_WAV_CASE_PCM, test_wav_load_pcm_16bit_and_unload },
    { TEST_WAV_CASE_CORRUPT, test_wav_corrupt_headers_and_oom }
};

void test_loader_audio_wav_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_WAV_SUITE_NAME;
    suite.cases = WAV_TEST_CASES;
    suite.case_count = sizeof(WAV_TEST_CASES) / sizeof(WAV_TEST_CASES[0]);
    test_runner_register_suite(runner, &suite);
}
