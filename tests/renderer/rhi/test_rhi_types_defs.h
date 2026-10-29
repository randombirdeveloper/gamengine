#ifndef TESTS_RENDERER_RHI_TEST_RHI_TYPES_DEFS_H
#define TESTS_RENDERER_RHI_TEST_RHI_TYPES_DEFS_H

#include <stdint.h>
#include <stddef.h>

#define TEST_RHI_BUFFER_SIZE_VALID (1024U)
#define TEST_RHI_BUFFER_SIZE_ZERO (0U)

#define TEST_RHI_TEX_WIDTH (256U)
#define TEST_RHI_TEX_HEIGHT (256U)
#define TEST_RHI_TEX_LAYERS (1U)
#define TEST_RHI_TEX_MIPS (1U)
#define TEST_RHI_TEX_SAMPLES (1U)

#define TEST_RHI_ANISOTROPY_VALID (4.0f)
#define TEST_RHI_ANISOTROPY_INVALID (0.5f)

#define TEST_RHI_BYTECODE_SIZE (64U)
#define TEST_RHI_ENTRYPOINT_MAIN "main"

#define TEST_RHI_SLOT_ZERO (0U)
#define TEST_RHI_SLOT_ONE (1U)
#define TEST_RHI_OFFSET_ZERO (0U)
#define TEST_RHI_OFFSET_SIXTEEN (16U)
#define TEST_RHI_STRIDE_THIRTYTWO (32U)

#define TEST_RHI_GEN_VALID (1U)
#define TEST_RHI_GEN_ZERO (0U)

#define TEST_RHI_TYPES_SUITE_NAME "rhi_types"
#define TEST_RHI_TYPES_CASE_BUFFER_TEX "rhi_buffer_and_texture_desc"
#define TEST_RHI_TYPES_CASE_SAMP_SHADER "rhi_sampler_and_shader_desc"
#define TEST_RHI_TYPES_CASE_PIPE_RP "rhi_pipeline_and_render_pass_desc"
#define TEST_RHI_TYPES_CASE_HANDLES "rhi_handles"

#endif
