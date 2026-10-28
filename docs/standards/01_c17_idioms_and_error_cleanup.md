# Engineering Standard 01: Compliant C17 Idioms, Resource Cleanup & Table-Driven DRY

## 1. Purpose

Because comments, magic literals, raw heap calls, and `> 300`-line files are strictly prohibited, all contributors must apply consistent, crystal-clear C17 structural idioms across every subsystem.

---

## 2. Idiom 1: Reverse-Order Deterministic Cleanup on Partial Initialization Failure

Whenever creating a context struct that allocates multiple internal buffers or sub-handles, check every `EngineResult` step and roll back already-acquired resources cleanly in reverse acquisition order—guaranteeing **zero memory leaks** during Tier-3 `FailingAllocator` OOM sweeps:

```c
#include "audio/audio_mixer.h"
#include "audio/audio_defs.h"

struct AudioMixer {
    Allocator *allocator;
    float *bus_scratch_samples;
    size_t scratch_size_bytes;
    void *voice_pool_storage;
    size_t voice_pool_bytes;
};

EngineResult audio_mixer_create(
    Allocator *allocator,
    const AudioMixerConfig *config,
    AudioMixer **out_mixer)
{
    AudioMixer *mixer = NULL;
    EngineResult status = ENGINE_RESULT_OK;

    if (allocator == NULL || config == NULL || out_mixer == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_mixer = NULL;

    if (config->max_voices < AUDIO_MIN_VOICE_COUNT ||
        config->mix_chunk_frames < AUDIO_MIN_CHUNK_FRAMES) {
        return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
    }

    status = allocator_alloc(
        allocator,
        sizeof(AudioMixer),
        AUDIO_SIMD_ALIGNMENT_BYTES,
        (void **)&mixer);
    if (status != ENGINE_RESULT_OK) {
        return status;
    }

    *mixer = (AudioMixer){0};
    mixer->allocator = allocator;
    mixer->scratch_size_bytes =
        (size_t)config->mix_chunk_frames * (size_t)config->channel_count * sizeof(float);
    mixer->voice_pool_bytes =
        (size_t)config->max_voices * AUDIO_VOICE_SLOT_STRIDE_BYTES;

    status = allocator_alloc(
        allocator,
        mixer->scratch_size_bytes,
        AUDIO_SIMD_ALIGNMENT_BYTES,
        (void **)&mixer->bus_scratch_samples);
    if (status != ENGINE_RESULT_OK) {
        (void)allocator_free(allocator, mixer, sizeof(AudioMixer));
        return status;
    }

    status = allocator_alloc(
        allocator,
        mixer->voice_pool_bytes,
        AUDIO_DEFAULT_ALIGNMENT_BYTES,
        &mixer->voice_pool_storage);
    if (status != ENGINE_RESULT_OK) {
        (void)allocator_free(allocator, mixer->bus_scratch_samples, mixer->scratch_size_bytes);
        (void)allocator_free(allocator, mixer, sizeof(AudioMixer));
        return status;
    }

    *out_mixer = mixer;
    return ENGINE_RESULT_OK;
}
```

---

## 3. Idiom 2: Table-Driven Dispatch Instead of Repetitive Branching (DRY)

Never write sprawling `if / else if` ladders mapping config tokens, enum IDs, or asset types. Declare a `static const` descriptor table using macros from `*_defs.h` and iterate once:

```c
typedef struct PresentModeMapping {
    const char *config_token;
    RhiPresentMode rhi_mode;
} PresentModeMapping;

static const PresentModeMapping k_present_mode_table[] = {
    { RHI_CFG_TOKEN_VSYNC, RHI_PRESENT_MODE_VSYNC },
    { RHI_CFG_TOKEN_IMMEDIATE, RHI_PRESENT_MODE_IMMEDIATE },
    { RHI_CFG_TOKEN_MAILBOX, RHI_PRESENT_MODE_MAILBOX }
};

EngineResult rhi_parse_present_mode(
    StringView token,
    RhiPresentMode *out_mode)
{
    size_t entry_count = sizeof(k_present_mode_table) / sizeof(k_present_mode_table[RHI_FIRST_INDEX]);
    size_t entry_index = RHI_FIRST_INDEX;

    if (out_mode == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }

    for (entry_index = RHI_FIRST_INDEX; entry_index < entry_count; entry_index += RHI_INDEX_STEP) {
        StringView candidate = string_view_from_cstr(k_present_mode_table[entry_index].config_token);
        if (string_view_equals(token, candidate)) {
            *out_mode = k_present_mode_table[entry_index].rhi_mode;
            return ENGINE_RESULT_OK;
        }
    }

    return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
}
```

---

## 4. Idiom 3: Automated Tier-3 OOM Allocation Sweep in Unit Tests

Every module that allocates memory **MUST** execute this exact deterministic sweep pattern in its `test_<module>.c` suite:

```c
EngineResult verify_mixer_oom_resilience(TestContext *test_ctx)
{
    TrackingAllocator tracker = {0};
    FailingAllocator failer = {0};
    Allocator *tracked_alloc = NULL;
    Allocator *failing_alloc = NULL;
    AudioMixer *mixer = NULL;
    AudioMixerConfig cfg = make_valid_test_mixer_config();
    uint32_t baseline_alloc_calls = TEST_COUNT_ZERO;
    uint32_t fail_index = TEST_INDEX_FIRST;

    tracking_allocator_init(&tracker, test_context_backing_allocator(test_ctx), &tracked_alloc);
    test_check_result_eq(test_ctx, ENGINE_RESULT_OK, audio_mixer_create(tracked_alloc, &cfg, &mixer));
    baseline_alloc_calls = tracking_allocator_total_alloc_calls(&tracker);
    test_check_result_eq(test_ctx, ENGINE_RESULT_OK, audio_mixer_destroy(mixer));
    test_check_u64_eq(test_ctx, TEST_SIZE_ZERO, tracking_allocator_active_bytes(&tracker));

    for (fail_index = TEST_INDEX_FIRST; fail_index < baseline_alloc_calls; fail_index += TEST_STEP_ONE) {
        mixer = NULL;
        failing_allocator_init(&failer, tracked_alloc, fail_index, &failing_alloc);
        test_check_result_eq(
            test_ctx,
            ENGINE_RESULT_ERR_OUT_OF_MEMORY,
            audio_mixer_create(failing_alloc, &cfg, &mixer));
        test_check_ptr_null(test_ctx, mixer);
        test_check_u64_eq(test_ctx, TEST_SIZE_ZERO, tracking_allocator_active_bytes(&tracker));
    }

    return ENGINE_RESULT_OK;
}
```
