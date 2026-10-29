#include "assets/loader_audio_wav.h"
#include <string.h>

static uint32_t read_u32_le(const uint8_t *p)
{
    return (uint32_t)p[ASSET_INDEX_FIRST]
        | ((uint32_t)p[ASSET_OFFSET_1] << ASSET_SHIFT_8)
        | ((uint32_t)p[ASSET_OFFSET_2] << ASSET_SHIFT_16)
        | ((uint32_t)p[ASSET_OFFSET_3] << ASSET_SHIFT_24);
}

static uint16_t read_u16_le(const uint8_t *p)
{
    return (uint16_t)((uint32_t)p[ASSET_INDEX_FIRST]
        | ((uint32_t)p[ASSET_OFFSET_1] << ASSET_SHIFT_8));
}

ENGINE_NODISCARD EngineResult loader_audio_wav_create_vtable(
    AssetLoaderVTable *out_vtable)
{
    if (out_vtable == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    out_vtable->asset_type = ASSET_TYPE_AUDIO_WAV;
    out_vtable->load_from_bytes = loader_audio_wav_load;
    out_vtable->unload_resource = loader_audio_wav_unload;
    out_vtable->can_hot_reload = loader_audio_wav_can_hot_reload;
    return ENGINE_RESULT_OK;
}

static float clamp_sample(float s)
{
    if (s < ASSET_WAV_CLAMP_MIN) {
        return ASSET_WAV_CLAMP_MIN;
    }
    if (s > ASSET_WAV_CLAMP_MAX) {
        return ASSET_WAV_CLAMP_MAX;
    }
    return s;
}

static void decode_samples(
    const uint8_t *src,
    uint16_t format,
    uint16_t bits,
    size_t total_samples,
    float *dst)
{
    if (format == ASSET_WAV_FORMAT_IEEE_FLOAT && bits == ASSET_WAV_BITS_32) {
        memcpy(dst, src, total_samples * sizeof(float));
        for (size_t i = ASSET_INDEX_FIRST; i < total_samples; i += ASSET_INDEX_STEP) {
            dst[i] = clamp_sample(dst[i]);
        }
        return;
    }
    for (size_t i = ASSET_INDEX_FIRST; i < total_samples; i += ASSET_INDEX_STEP) {
        float sample = ASSET_FLOAT_ZERO;
        if (bits == ASSET_WAV_BITS_8) {
            uint8_t u8 = src[i];
            sample = ((float)u8 - ASSET_WAV_8BIT_OFFSET) / ASSET_WAV_8BIT_SCALE;
        } else if (bits == ASSET_WAV_BITS_16) {
            size_t off = i * ASSET_STRIDE_2;
            int16_t i16 = (int16_t)read_u16_le(&src[off]);
            sample = (float)i16 / ASSET_WAV_16BIT_SCALE;
        } else if (bits == ASSET_WAV_BITS_24) {
            size_t off = i * ASSET_STRIDE_3;
            int32_t val = (int32_t)((uint32_t)src[off]
                | ((uint32_t)src[off + ASSET_OFFSET_1] << ASSET_SHIFT_8)
                | ((uint32_t)src[off + ASSET_OFFSET_2] << ASSET_SHIFT_16));
            if ((val & ASSET_WAV_SIGN_BIT_24) != ASSET_BYTE_ZERO) {
                val |= ASSET_WAV_SIGN_EXT_24;
            }
            sample = (float)val / ASSET_WAV_24BIT_SCALE;
        } else if (bits == ASSET_WAV_BITS_32) {
            size_t off = i * ASSET_STRIDE_4;
            int32_t i32 = (int32_t)read_u32_le(&src[off]);
            sample = (float)i32 / ASSET_WAV_32BIT_SCALE;
        }
        dst[i] = clamp_sample(sample);
    }
}

ENGINE_NODISCARD EngineResult loader_audio_wav_load(
    Allocator *allocator,
    const uint8_t *bytes,
    size_t byte_count,
    void **out_asset_data)
{
    if (allocator == NULL || bytes == NULL || out_asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (byte_count < ASSET_WAV_MIN_HEADER_SIZE) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (read_u32_le(bytes) != ASSET_WAV_RIFF_MAGIC) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    if (read_u32_le(&bytes[ASSET_OFFSET_8]) != ASSET_WAV_WAVE_MAGIC) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    size_t offset = ASSET_WAV_HEADER_FMT_OFFSET;
    bool fmt_found = false;
    bool data_found = false;
    uint16_t audio_format = ASSET_COUNT_ZERO;
    uint16_t num_channels = ASSET_COUNT_ZERO;
    uint32_t sample_rate = ASSET_COUNT_ZERO;
    uint16_t bits_per_sample = ASSET_COUNT_ZERO;
    size_t data_offset = ASSET_INDEX_FIRST;
    size_t data_size = ASSET_COUNT_ZERO;

    while (offset + ASSET_WAV_CHUNK_HEADER_SIZE <= byte_count) {
        uint32_t chunk_id = read_u32_le(&bytes[offset]);
        uint32_t chunk_size = read_u32_le(&bytes[offset + ASSET_OFFSET_4]);
        size_t chunk_payload = offset + ASSET_WAV_CHUNK_HEADER_SIZE;
        if (chunk_id == ASSET_WAV_FMT_MAGIC) {
            if (chunk_size < ASSET_WAV_MIN_FMT_SIZE || chunk_payload + chunk_size > byte_count) {
                return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
            }
            audio_format = read_u16_le(&bytes[chunk_payload]);
            num_channels = read_u16_le(&bytes[chunk_payload + ASSET_OFFSET_2]);
            sample_rate = read_u32_le(&bytes[chunk_payload + ASSET_OFFSET_4]);
            bits_per_sample = read_u16_le(&bytes[chunk_payload + ASSET_OFFSET_14]);
            if (num_channels < ASSET_WAV_MIN_CHANNELS || num_channels > ASSET_WAV_MAX_CHANNELS) {
                return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
            }
            if (audio_format != ASSET_WAV_FORMAT_PCM && audio_format != ASSET_WAV_FORMAT_IEEE_FLOAT) {
                return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
            }
            fmt_found = true;
        } else if (chunk_id == ASSET_WAV_DATA_MAGIC) {
            data_offset = chunk_payload;
            data_size = (chunk_payload + chunk_size <= byte_count) ? chunk_size : (byte_count - chunk_payload);
            data_found = true;
        }
        size_t step = ASSET_WAV_CHUNK_HEADER_SIZE + ((chunk_size + ASSET_WAV_CHUNK_ALIGN_PAD) & ASSET_WAV_CHUNK_ALIGN_MASK);
        if (offset + step < offset) {
            return ENGINE_RESULT_ERR_NUMERIC_OVERFLOW;
        }
        offset += step;
    }
    if (!fmt_found || !data_found || bits_per_sample == ASSET_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    size_t bytes_per_sample = bits_per_sample / ASSET_WAV_BITS_8;
    if (bytes_per_sample == ASSET_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    size_t total_samples = data_size / bytes_per_sample;
    if (total_samples == ASSET_COUNT_ZERO) {
        return ENGINE_RESULT_ERR_ASSET_CORRUPT_FORMAT;
    }
    size_t sample_bytes = total_samples * sizeof(float);
    size_t total_alloc = sizeof(AssetAudioWav) + sample_bytes;
    void *mem = NULL;
    EngineResult alloc_res = allocator_alloc(allocator, total_alloc, ASSET_ALIGN_WAV, &mem);
    if (alloc_res != ENGINE_RESULT_OK) {
        return alloc_res;
    }
    AssetAudioWav *wav = (AssetAudioWav *)mem;
    wav->sample_rate = sample_rate;
    wav->channel_count = num_channels;
    wav->bits_per_sample = bits_per_sample;
    wav->frame_count = (uint32_t)(total_samples / num_channels);
    wav->total_samples = total_samples;
    wav->samples_interleaved_f32 = (float *)(wav + ASSET_INDEX_STEP);
    decode_samples(&bytes[data_offset], audio_format, bits_per_sample, total_samples, wav->samples_interleaved_f32);
    *out_asset_data = wav;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult loader_audio_wav_unload(
    Allocator *allocator,
    void *asset_data)
{
    if (allocator == NULL || asset_data == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    AssetAudioWav *wav = (AssetAudioWav *)asset_data;
    size_t total_alloc = sizeof(AssetAudioWav) + (wav->total_samples * sizeof(float));
    engine_result_ignore(allocator_free(allocator, wav, total_alloc));
    return ENGINE_RESULT_OK;
}

bool loader_audio_wav_can_hot_reload(void)
{
    return true;
}
