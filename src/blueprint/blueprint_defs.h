#ifndef BLUEPRINT_DEFS_H
#define BLUEPRINT_DEFS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "core/engine_result.h"
#include "math/vec2.h"
#include "math/vec3.h"

#define BLUEPRINT_MAX_PINS_PER_NODE ((uint32_t)8U)
#define BLUEPRINT_MAX_NODES ((uint32_t)64U)
#define BLUEPRINT_MAX_CONNECTIONS ((uint32_t)128U)
#define BLUEPRINT_MAX_VARIABLES ((uint32_t)32U)
#define BLUEPRINT_MAX_INSTRUCTIONS ((uint32_t)256U)
#define BLUEPRINT_MAX_REGISTERS ((uint32_t)32U)
#define BLUEPRINT_MAX_CALL_STACK ((uint32_t)16U)

#define BLUEPRINT_NAME_MAX_BYTES ((size_t)32U)

#define BLUEPRINT_U32_ZERO ((uint32_t)0U)
#define BLUEPRINT_U32_ONE ((uint32_t)1U)
#define BLUEPRINT_U32_INVALID ((uint32_t)0xFFFFFFFFU)

#define BLUEPRINT_I32_ZERO ((int32_t)0)
#define BLUEPRINT_I64_ZERO ((int64_t)0LL)
#define BLUEPRINT_F32_ZERO ((float)0.0f)
#define BLUEPRINT_F32_ONE ((float)1.0f)
#define BLUEPRINT_F32_EPSILON ((float)0.0001f)

#define BLUEPRINT_SIZE_ZERO ((size_t)0U)
#define BLUEPRINT_SIZE_ONE ((size_t)1U)

typedef enum BlueprintPinType
{
    BLUEPRINT_PIN_TYPE_EXEC = 0,
    BLUEPRINT_PIN_TYPE_INT = 1,
    BLUEPRINT_PIN_TYPE_FLOAT = 2,
    BLUEPRINT_PIN_TYPE_BOOL = 3,
    BLUEPRINT_PIN_TYPE_VEC2 = 4,
    BLUEPRINT_PIN_TYPE_VEC3 = 5,
    BLUEPRINT_PIN_TYPE_ENTITY = 6
} BlueprintPinType;

typedef enum BlueprintPinDir
{
    BLUEPRINT_PIN_DIR_INPUT = 0,
    BLUEPRINT_PIN_DIR_OUTPUT = 1
} BlueprintPinDir;

typedef enum BlueprintNodeKind
{
    BLUEPRINT_NODE_KIND_EVENT = 0,
    BLUEPRINT_NODE_KIND_ACTION = 1,
    BLUEPRINT_NODE_KIND_MATH = 2,
    BLUEPRINT_NODE_KIND_LOGIC = 3,
    BLUEPRINT_NODE_KIND_VARIABLE = 4
} BlueprintNodeKind;

typedef enum BlueprintOpcode
{
    BLUEPRINT_OP_NOP = 0,
    BLUEPRINT_OP_CONST_F32 = 1,
    BLUEPRINT_OP_CONST_I32 = 2,
    BLUEPRINT_OP_CONST_BOOL = 3,
    BLUEPRINT_OP_ADD_F32 = 4,
    BLUEPRINT_OP_SUB_F32 = 5,
    BLUEPRINT_OP_MUL_F32 = 6,
    BLUEPRINT_OP_DIV_F32 = 7,
    BLUEPRINT_OP_ADD_VEC3 = 8,
    BLUEPRINT_OP_CMP_EQ = 9,
    BLUEPRINT_OP_CMP_GT = 10,
    BLUEPRINT_OP_JUMP = 11,
    BLUEPRINT_OP_JUMP_IF_FALSE = 12,
    BLUEPRINT_OP_CALL_ACTION = 13,
    BLUEPRINT_OP_GET_VAR = 14,
    BLUEPRINT_OP_SET_VAR = 15,
    BLUEPRINT_OP_HALT = 16
} BlueprintOpcode;

typedef enum BlueprintVmState
{
    BLUEPRINT_VM_STATE_READY = 0,
    BLUEPRINT_VM_STATE_RUNNING = 1,
    BLUEPRINT_VM_STATE_PAUSED = 2,
    BLUEPRINT_VM_STATE_HALTED = 3,
    BLUEPRINT_VM_STATE_ERROR = 4
} BlueprintVmState;

typedef struct BlueprintValue
{
    BlueprintPinType type;
    union
    {
        int32_t val_i32;
        float val_f32;
        bool val_bool;
        Vec2 val_v2;
        Vec3 val_v3;
        uint64_t val_entity;
    } as;
} BlueprintValue;

typedef struct BlueprintInstruction
{
    BlueprintOpcode opcode;
    uint32_t reg_dst;
    uint32_t reg_src_a;
    uint32_t reg_src_b;
    BlueprintValue immediate;
} BlueprintInstruction;

#endif
