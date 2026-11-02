#ifndef ASSETS_MESH_OBJ_DEFS_H
#define ASSETS_MESH_OBJ_DEFS_H

#include <stddef.h>
#include <stdint.h>
#include <float.h>
#include "assets/mesh_3d_defs.h"

#define MESH_OBJ_MAX_LINE_BYTES ((size_t)256U)
#define MESH_OBJ_MAX_VERTICES ((uint32_t)4096U)
#define MESH_OBJ_MAX_INDICES ((uint32_t)12288U)

#define MESH_OBJ_CHAR_SPACE ' '
#define MESH_OBJ_CHAR_TAB '\t'
#define MESH_OBJ_CHAR_NEWLINE '\n'
#define MESH_OBJ_CHAR_CR '\r'
#define MESH_OBJ_CHAR_SLASH '/'
#define MESH_OBJ_CHAR_HASH '#'
#define MESH_OBJ_CHAR_V 'v'
#define MESH_OBJ_CHAR_N 'n'
#define MESH_OBJ_CHAR_T 't'
#define MESH_OBJ_CHAR_F 'f'
#define MESH_OBJ_CHAR_NULL '\0'
#define MESH_OBJ_CHAR_MINUS '-'
#define MESH_OBJ_CHAR_PLUS '+'
#define MESH_OBJ_CHAR_EXPONENT 'e'
#define MESH_OBJ_CHAR_EXPONENT_UPPER 'E'
#define MESH_OBJ_EXPONENT_LIMIT 1000
#define MESH_OBJ_CHAR_DOT '.'
#define MESH_OBJ_CHAR_DIGIT_0 '0'
#define MESH_OBJ_CHAR_DIGIT_9 '9'

#define MESH_OBJ_U32_ZERO ((uint32_t)0U)
#define MESH_OBJ_U32_ONE ((uint32_t)1U)
#define MESH_OBJ_U32_TWO ((uint32_t)2U)
#define MESH_OBJ_U32_THREE ((uint32_t)3U)
#define MESH_OBJ_U32_TEN ((uint32_t)10U)

#define MESH_OBJ_I32_ZERO ((int32_t)0)
#define MESH_OBJ_I32_ONE ((int32_t)1)
#define MESH_OBJ_I32_NEG_ONE ((int32_t)-1)
#define MESH_OBJ_I32_TEN ((int32_t)10)

#define MESH_OBJ_SIZE_ZERO ((size_t)0U)
#define MESH_OBJ_SIZE_ONE ((size_t)1U)

#define MESH_OBJ_FLOAT_ZERO ((float)0.0f)
#define MESH_OBJ_FLOAT_ONE ((float)1.0f)
#define MESH_OBJ_FLOAT_TEN ((float)10.0f)
#define MESH_OBJ_DOUBLE_ZERO 0.0
#define MESH_OBJ_DOUBLE_ONE 1.0
#define MESH_OBJ_DOUBLE_TEN 10.0
#define MESH_OBJ_PARSE_EMPTY {0}
#define MESH_OBJ_FLOAT_LARGE ((float)1000000.0f)
#define MESH_OBJ_FLOAT_NEG_LARGE ((float)-1000000.0f)

typedef struct MeshObjParseResult {
    uint32_t vertex_count;
    uint32_t index_count;
    AABB3 bounds;
} MeshObjParseResult;

#endif
