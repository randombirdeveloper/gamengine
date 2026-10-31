#include "blueprint/blueprint_vm.h"
#include <string.h>

EngineResult blueprint_vm_init(
    BlueprintVm *vm,
    Allocator *allocator)
{
    if (vm == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(vm, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintVm));
    vm->allocator = allocator;
    vm->state = BLUEPRINT_VM_STATE_READY;
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_vm_cleanup(
    BlueprintVm *vm)
{
    if (vm == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(vm, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintVm));
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_vm_load_program(
    BlueprintVm *vm,
    const BlueprintProgram *program)
{
    if (vm == NULL || program == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    vm->program = program;
    vm->pc = BLUEPRINT_U32_ZERO;
    vm->state = BLUEPRINT_VM_STATE_READY;
    vm->variable_count = program->variable_count;
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < program->variable_count; ++i) {
        vm->variables[i] = program->variables[i].initial_value;
    }
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_vm_set_action_handler(
    BlueprintVm *vm,
    BlueprintActionHandler handler,
    void *user_data)
{
    if (vm == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    vm->action_handler = handler;
    vm->action_user_data = user_data;
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_vm_reset(
    BlueprintVm *vm)
{
    if (vm == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    vm->pc = BLUEPRINT_U32_ZERO;
    vm->state = BLUEPRINT_VM_STATE_READY;
    memset(vm->registers, (int)BLUEPRINT_U32_ZERO, sizeof(vm->registers));
    if (vm->program != NULL) {
        vm->variable_count = vm->program->variable_count;
        for (uint32_t i = BLUEPRINT_U32_ZERO; i < vm->program->variable_count; ++i) {
            vm->variables[i] = vm->program->variables[i].initial_value;
        }
    }
    return ENGINE_RESULT_OK;
}

static void exec_arithmetic(
    BlueprintVm *vm,
    const BlueprintInstruction *ins)
{
    uint32_t dst = ins->reg_dst;
    uint32_t sa = ins->reg_src_a;
    uint32_t sb = ins->reg_src_b;
    if (dst >= BLUEPRINT_MAX_REGISTERS || sa >= BLUEPRINT_MAX_REGISTERS || sb >= BLUEPRINT_MAX_REGISTERS) {
        return;
    }
    if (ins->opcode == BLUEPRINT_OP_ADD_F32) {
        vm->registers[dst].type = BLUEPRINT_PIN_TYPE_FLOAT;
        vm->registers[dst].as.val_f32 = vm->registers[sa].as.val_f32 + vm->registers[sb].as.val_f32;
    } else if (ins->opcode == BLUEPRINT_OP_SUB_F32) {
        vm->registers[dst].type = BLUEPRINT_PIN_TYPE_FLOAT;
        vm->registers[dst].as.val_f32 = vm->registers[sa].as.val_f32 - vm->registers[sb].as.val_f32;
    } else if (ins->opcode == BLUEPRINT_OP_MUL_F32) {
        vm->registers[dst].type = BLUEPRINT_PIN_TYPE_FLOAT;
        vm->registers[dst].as.val_f32 = vm->registers[sa].as.val_f32 * vm->registers[sb].as.val_f32;
    } else if (ins->opcode == BLUEPRINT_OP_DIV_F32) {
        float denom = vm->registers[sb].as.val_f32;
        if (denom > -BLUEPRINT_F32_EPSILON && denom < BLUEPRINT_F32_EPSILON) {
            denom = BLUEPRINT_F32_ONE;
        }
        vm->registers[dst].type = BLUEPRINT_PIN_TYPE_FLOAT;
        vm->registers[dst].as.val_f32 = vm->registers[sa].as.val_f32 / denom;
    } else if (ins->opcode == BLUEPRINT_OP_ADD_VEC3) {
        vm->registers[dst].type = BLUEPRINT_PIN_TYPE_VEC3;
        vm->registers[dst].as.val_v3 = vec3_add(vm->registers[sa].as.val_v3, vm->registers[sb].as.val_v3);
    }
}

EngineResult blueprint_vm_step(
    BlueprintVm *vm)
{
    if (vm == NULL || vm->program == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (vm->state == BLUEPRINT_VM_STATE_HALTED || vm->state == BLUEPRINT_VM_STATE_ERROR) {
        return ENGINE_RESULT_OK;
    }
    if (vm->pc >= vm->program->instruction_count) {
        vm->state = BLUEPRINT_VM_STATE_HALTED;
        return ENGINE_RESULT_OK;
    }
    const BlueprintInstruction *ins = &vm->program->instructions[vm->pc];
    vm->pc += BLUEPRINT_U32_ONE;
    vm->state = BLUEPRINT_VM_STATE_RUNNING;

    if (ins->opcode == BLUEPRINT_OP_NOP) {
        return ENGINE_RESULT_OK;
    }
    if (ins->opcode == BLUEPRINT_OP_CONST_F32 || ins->opcode == BLUEPRINT_OP_CONST_I32 || ins->opcode == BLUEPRINT_OP_CONST_BOOL) {
        if (ins->reg_dst < BLUEPRINT_MAX_REGISTERS) {
            vm->registers[ins->reg_dst] = ins->immediate;
        }
        return ENGINE_RESULT_OK;
    }
    if (ins->opcode >= BLUEPRINT_OP_ADD_F32 && ins->opcode <= BLUEPRINT_OP_ADD_VEC3) {
        exec_arithmetic(vm, ins);
        return ENGINE_RESULT_OK;
    }
    if (ins->opcode == BLUEPRINT_OP_CMP_EQ &&
        ins->reg_dst < BLUEPRINT_MAX_REGISTERS &&
        ins->reg_src_a < BLUEPRINT_MAX_REGISTERS &&
        ins->reg_src_b < BLUEPRINT_MAX_REGISTERS) {
        bool eq = (vm->registers[ins->reg_src_a].as.val_i32 == vm->registers[ins->reg_src_b].as.val_i32);
        vm->registers[ins->reg_dst].type = BLUEPRINT_PIN_TYPE_BOOL;
        vm->registers[ins->reg_dst].as.val_bool = eq;
        return ENGINE_RESULT_OK;
    }
    if (ins->opcode == BLUEPRINT_OP_CMP_GT &&
        ins->reg_dst < BLUEPRINT_MAX_REGISTERS &&
        ins->reg_src_a < BLUEPRINT_MAX_REGISTERS &&
        ins->reg_src_b < BLUEPRINT_MAX_REGISTERS) {
        bool gt = (vm->registers[ins->reg_src_a].as.val_f32 > vm->registers[ins->reg_src_b].as.val_f32);
        vm->registers[ins->reg_dst].type = BLUEPRINT_PIN_TYPE_BOOL;
        vm->registers[ins->reg_dst].as.val_bool = gt;
        return ENGINE_RESULT_OK;
    }
    if (ins->opcode == BLUEPRINT_OP_JUMP) {
        vm->pc = (uint32_t)ins->immediate.as.val_i32;
        return ENGINE_RESULT_OK;
    }
    if (ins->opcode == BLUEPRINT_OP_JUMP_IF_FALSE) {
        if (ins->reg_src_a < BLUEPRINT_MAX_REGISTERS && !vm->registers[ins->reg_src_a].as.val_bool) {
            vm->pc = (uint32_t)ins->immediate.as.val_i32;
        }
        return ENGINE_RESULT_OK;
    }
    if (ins->opcode == BLUEPRINT_OP_CALL_ACTION) {
        if (vm->action_handler != NULL) {
            BlueprintValue res_val;
            memset(&res_val, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
            vm->action_handler(vm->action_user_data, (uint32_t)ins->immediate.as.val_i32, vm->registers, BLUEPRINT_MAX_REGISTERS, &res_val);
            if (ins->reg_dst < BLUEPRINT_MAX_REGISTERS) {
                vm->registers[ins->reg_dst] = res_val;
            }
        }
        return ENGINE_RESULT_OK;
    }
    if (ins->opcode == BLUEPRINT_OP_GET_VAR) {
        uint32_t vidx = (uint32_t)ins->immediate.as.val_i32;
        if (vidx < vm->variable_count && ins->reg_dst < BLUEPRINT_MAX_REGISTERS) {
            vm->registers[ins->reg_dst] = vm->variables[vidx];
        }
        return ENGINE_RESULT_OK;
    }
    if (ins->opcode == BLUEPRINT_OP_SET_VAR) {
        uint32_t vidx = (uint32_t)ins->immediate.as.val_i32;
        if (vidx < vm->variable_count && ins->reg_src_a < BLUEPRINT_MAX_REGISTERS) {
            vm->variables[vidx] = vm->registers[ins->reg_src_a];
        }
        return ENGINE_RESULT_OK;
    }
    if (ins->opcode == BLUEPRINT_OP_HALT) {
        vm->state = BLUEPRINT_VM_STATE_HALTED;
        return ENGINE_RESULT_OK;
    }
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_vm_run(
    BlueprintVm *vm,
    uint32_t max_steps)
{
    if (vm == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    uint32_t steps = BLUEPRINT_U32_ZERO;
    while (vm->state != BLUEPRINT_VM_STATE_HALTED && vm->state != BLUEPRINT_VM_STATE_ERROR && steps < max_steps) {
        EngineResult res = blueprint_vm_step(vm);
        if (res != ENGINE_RESULT_OK) {
            vm->state = BLUEPRINT_VM_STATE_ERROR;
            return res;
        }
        steps += BLUEPRINT_U32_ONE;
    }
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_vm_set_register(
    BlueprintVm *vm,
    uint32_t reg_idx,
    BlueprintValue val)
{
    if (vm == NULL || reg_idx >= BLUEPRINT_MAX_REGISTERS) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    vm->registers[reg_idx] = val;
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_vm_get_register(
    const BlueprintVm *vm,
    uint32_t reg_idx,
    BlueprintValue *out_val)
{
    if (vm == NULL || reg_idx >= BLUEPRINT_MAX_REGISTERS || out_val == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_val = vm->registers[reg_idx];
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_vm_set_variable(
    BlueprintVm *vm,
    uint32_t var_idx,
    BlueprintValue val)
{
    if (vm == NULL || var_idx >= vm->variable_count) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    vm->variables[var_idx] = val;
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_vm_get_variable(
    const BlueprintVm *vm,
    uint32_t var_idx,
    BlueprintValue *out_val)
{
    if (vm == NULL || var_idx >= vm->variable_count || out_val == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    *out_val = vm->variables[var_idx];
    return ENGINE_RESULT_OK;
}
