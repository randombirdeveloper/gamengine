#ifndef ASSETS_ASSET_DEFS_H
#define ASSETS_ASSET_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"
#include "core/string_view.h"
#include "memory/allocator.h"

#define ASSET_MAX_ENTRIES (256U)
#define ASSET_MAX_LOADERS (24U)
#define ASSET_MAX_NAME_BYTES (64U)
#define ASSET_MAX_URI_BYTES (128U)
#define ASSET_MAX_DEPENDENCIES (8U)
#define ASSET_INVALID_INDEX ((uint32_t)0xFFFFFFFFU)
#define ASSET_INITIAL_GENERATION (1U)
#define ASSET_REF_COUNT_ZERO (0U)
#define ASSET_REF_COUNT_INIT (1U)
#define ASSET_BYTE_ZERO (0)
#define ASSET_CHAR_NULL_TERMINATOR ('\0')
#define ASSET_CHAR_DOT ('.')
#define ASSET_INDEX_FIRST (0U)
#define ASSET_INDEX_STEP (1U)
#define ASSET_COUNT_ZERO (0U)
#define ASSET_COUNT_ONE (1U)
#define ASSET_GROWTH_FACTOR (2U)
#define ASSET_DEFAULT_CAPACITY (16U)

#define ASSET_ALIGN_RECORD (_Alignof(AssetManifestRecord))
#define ASSET_ALIGN_SLOT (_Alignof(AssetSlot))
#define ASSET_ALIGN_RAW (_Alignof(AssetRawBinary))
#define ASSET_ALIGN_WAV (_Alignof(AssetAudioWav))
#define ASSET_ALIGN_U8 (_Alignof(uint8_t))
#define ASSET_ALIGN_F32 (_Alignof(float))
#define ASSET_OFFSET_1 (1U)
#define ASSET_OFFSET_2 (2U)
#define ASSET_OFFSET_3 (3U)
#define ASSET_OFFSET_4 (4U)
#define ASSET_OFFSET_8 (8U)
#define ASSET_OFFSET_14 (14U)
#define ASSET_OFFSET_16 (16U)
#define ASSET_OFFSET_20 (20U)
#define ASSET_OFFSET_22 (22U)
#define ASSET_OFFSET_24 (24U)
#define ASSET_OFFSET_28 (28U)
#define ASSET_OFFSET_32 (32U)
#define ASSET_OFFSET_34 (34U)
#define ASSET_OFFSET_36 (36U)
#define ASSET_OFFSET_40 (40U)
#define ASSET_OFFSET_44 (44U)
#define ASSET_STRIDE_2 (2U)
#define ASSET_STRIDE_3 (3U)
#define ASSET_STRIDE_4 (4U)
#define ASSET_FLOAT_ZERO (0.0f)

#define ASSET_TYPE_UNKNOWN ((AssetTypeId)0U)
#define ASSET_TYPE_RAW_BINARY ((AssetTypeId)1U)
#define ASSET_TYPE_AUDIO_WAV ((AssetTypeId)2U)
#define ASSET_TYPE_TEXTURE ((AssetTypeId)3U)
#define ASSET_TYPE_SHADER ((AssetTypeId)4U)
#define ASSET_TYPE_FONT_ATLAS ((AssetTypeId)5U)
#define ASSET_TYPE_SPRITE_ATLAS ((AssetTypeId)6U)
#define ASSET_TYPE_TILEMAP ((AssetTypeId)7U)
#define ASSET_TYPE_ANIMATION_CLIP ((AssetTypeId)8U)
#define ASSET_TYPE_MESH_3D ((AssetTypeId)9U)
#define ASSET_TYPE_MATERIAL_3D ((AssetTypeId)10U)
#define ASSET_TYPE_CUBEMAP ((AssetTypeId)11U)
#define ASSET_TYPE_SKELETON ((AssetTypeId)12U)
#define ASSET_TYPE_SKINNED_MESH ((AssetTypeId)13U)
#define ASSET_TYPE_SKELETAL_CLIP ((AssetTypeId)14U)

#define ASSET_TYPE_NAME_RAW "raw_binary"
#define ASSET_TYPE_NAME_AUDIO_WAV "audio_wav"
#define ASSET_TYPE_NAME_AUDIO_CLIP "audio_clip"
#define ASSET_TYPE_NAME_TEXTURE "texture"
#define ASSET_TYPE_NAME_SHADER "shader"
#define ASSET_TYPE_NAME_FONT_ATLAS "font_atlas"
#define ASSET_TYPE_NAME_SPRITE_ATLAS "sprite_atlas"
#define ASSET_TYPE_NAME_TILEMAP "tilemap"
#define ASSET_TYPE_NAME_ANIMATION_CLIP "animation_clip"
#define ASSET_TYPE_NAME_MESH_3D "mesh_3d"
#define ASSET_TYPE_NAME_MATERIAL_3D "material_3d"
#define ASSET_TYPE_NAME_CUBEMAP "cubemap"
#define ASSET_TYPE_NAME_SKELETON "skeleton"
#define ASSET_TYPE_NAME_SKINNED_MESH "skinned_mesh"
#define ASSET_TYPE_NAME_SKELETAL_CLIP "skeletal_clip"
#define ASSET_MANIFEST_SECTION_PREFIX "asset."
#define ASSET_FIELD_TYPE "type"
#define ASSET_FIELD_URI "uri"
#define ASSET_FIELD_DEPENDENCIES "dependencies"

#define ASSET_WAV_RIFF_MAGIC ((uint32_t)0x46464952U)
#define ASSET_WAV_WAVE_MAGIC ((uint32_t)0x45564157U)
#define ASSET_WAV_FMT_MAGIC ((uint32_t)0x20746D66U)
#define ASSET_WAV_DATA_MAGIC ((uint32_t)0x61746164U)
#define ASSET_WAV_FORMAT_PCM ((uint16_t)1U)
#define ASSET_WAV_FORMAT_IEEE_FLOAT ((uint16_t)3U)
#define ASSET_WAV_MIN_HEADER_SIZE (44U)
#define ASSET_WAV_MIN_FMT_SIZE (16U)
#define ASSET_WAV_MIN_CHANNELS (1U)
#define ASSET_WAV_MAX_CHANNELS (8U)
#define ASSET_WAV_BITS_8 (8U)
#define ASSET_WAV_BITS_16 (16U)
#define ASSET_WAV_BITS_24 (24U)
#define ASSET_WAV_BITS_32 (32U)
#define ASSET_WAV_8BIT_OFFSET (128.0f)
#define ASSET_WAV_8BIT_SCALE (128.0f)
#define ASSET_WAV_16BIT_SCALE (32768.0f)
#define ASSET_WAV_24BIT_SCALE (8388608.0f)
#define ASSET_WAV_32BIT_SCALE (2147483648.0f)
#define ASSET_WAV_CLAMP_MIN (-1.0f)
#define ASSET_WAV_CLAMP_MAX (1.0f)
#define ASSET_SHIFT_8 (8U)
#define ASSET_SHIFT_16 (16U)
#define ASSET_SHIFT_24 (24U)
#define ASSET_WAV_HEADER_FMT_OFFSET (12U)
#define ASSET_WAV_CHUNK_HEADER_SIZE (8U)
#define ASSET_WAV_CHUNK_ALIGN_PAD (1U)
#define ASSET_WAV_CHUNK_ALIGN_MASK (~(size_t)1U)
#define ASSET_WAV_SIGN_BIT_24 ((int32_t)0x00800000)
#define ASSET_WAV_SIGN_EXT_24 ((int32_t)0xFF000000)

typedef uint64_t AssetId;
typedef uint32_t AssetTypeId;

typedef struct AssetHandle {
    uint32_t slot_index;
    uint32_t generation;
} AssetHandle;

#define ASSET_HANDLE_INVALID ((AssetHandle){ ASSET_INVALID_INDEX, 0U })

typedef enum AssetLoadState {
    ASSET_STATE_UNLOADED = 0,
    ASSET_STATE_LOADING = 1,
    ASSET_STATE_READY = 2,
    ASSET_STATE_FAILED = 3
} AssetLoadState;

typedef struct AssetRawBinary {
    uint8_t *bytes;
    size_t byte_count;
} AssetRawBinary;

typedef struct AssetAudioWav {
    uint32_t sample_rate;
    uint16_t channel_count;
    uint16_t bits_per_sample;
    uint32_t frame_count;
    float *samples_interleaved_f32;
    size_t total_samples;
} AssetAudioWav;

typedef struct AssetTexture {
    uint32_t width;
    uint32_t height;
    uint32_t channels;
    uint32_t format;
    uint8_t *pixels;
    size_t pixel_bytes;
} AssetTexture;

typedef struct AssetShader {
    uint32_t stage;
    uint32_t format;
    char entry_point[32];
    uint8_t *bytecode;
    size_t bytecode_size;
} AssetShader;

typedef struct GlyphMetric {
    uint32_t codepoint;
    float uv_min_x;
    float uv_min_y;
    float uv_max_x;
    float uv_max_y;
    float width;
    float height;
    float bearing_x;
    float bearing_y;
    float advance_x;
} GlyphMetric;

typedef struct AssetFontAtlas {
    uint32_t atlas_width;
    uint32_t atlas_height;
    float font_size;
    uint32_t glyph_count;
    GlyphMetric *glyphs;
    uint8_t *atlas_pixels;
    size_t atlas_pixel_bytes;
} AssetFontAtlas;

typedef struct SpriteAtlasRegion {
    char name[ASSET_MAX_NAME_BYTES];
    uint64_t name_hash;
    float u_min;
    float v_min;
    float u_max;
    float v_max;
    float width;
    float height;
    float pivot_x;
    float pivot_y;
} SpriteAtlasRegion;

typedef struct AssetSpriteAtlas {
    char texture_name[ASSET_MAX_NAME_BYTES];
    uint64_t texture_name_hash;
    uint32_t atlas_width;
    uint32_t atlas_height;
    uint32_t region_count;
    SpriteAtlasRegion *regions;
} AssetSpriteAtlas;

typedef struct AssetTilemap {
    char tileset_name[ASSET_MAX_NAME_BYTES];
    uint64_t tileset_name_hash;
    uint32_t map_width;
    uint32_t map_height;
    float tile_width;
    float tile_height;
    uint32_t layer_count;
    uint32_t *tile_data;
} AssetTilemap;

typedef struct AssetLoaderVTable {
    AssetTypeId asset_type;
    EngineResult (*load_from_bytes)(
        Allocator *allocator,
        const uint8_t *bytes,
        size_t byte_count,
        void **out_asset_data);
    EngineResult (*unload_resource)(
        Allocator *allocator,
        void *asset_data);
    bool (*can_hot_reload)(void);
} AssetLoaderVTable;

typedef struct AssetManifestRecord {
    AssetId asset_id;
    char logical_name[ASSET_MAX_NAME_BYTES];
    size_t logical_name_length;
    AssetTypeId asset_type;
    char type_name[ASSET_MAX_NAME_BYTES];
    size_t type_name_length;
    char uri[ASSET_MAX_URI_BYTES];
    size_t uri_length;
    AssetId dependencies[ASSET_MAX_DEPENDENCIES];
    size_t dependency_count;
} AssetManifestRecord;

typedef struct AssetSlot {
    AssetId asset_id;
    char logical_name[ASSET_MAX_NAME_BYTES];
    size_t logical_name_length;
    char uri[ASSET_MAX_URI_BYTES];
    size_t uri_length;
    AssetTypeId asset_type;
    AssetLoadState state;
    uint32_t generation;
    uint32_t ref_count;
    void *asset_data;
} AssetSlot;

static inline bool asset_handle_is_valid(AssetHandle handle)
{
    return handle.slot_index != ASSET_INVALID_INDEX && handle.generation != 0U;
}

static inline bool asset_handle_equal(AssetHandle a, AssetHandle b)
{
    return a.slot_index == b.slot_index && a.generation == b.generation;
}

static inline void asset_string_copy(char *dst, size_t dst_cap, const char *src, size_t src_len)
{
    if (dst_cap == 0U) {
        return;
    }
    size_t copy_len = src_len < dst_cap - 1U ? src_len : dst_cap - 1U;
    for (size_t i = 0U; i < copy_len; ++i) {
        dst[i] = src[i];
    }
    dst[copy_len] = ASSET_CHAR_NULL_TERMINATOR;
}

#endif
