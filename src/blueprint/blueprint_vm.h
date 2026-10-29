#ifndef BLUEPRINT_VM_H
#define BLUEPRINT_VM_H

#include "blueprint/blueprint_compiler.h"

typedef EngineResult (*BlueprintActionHandler)(
    void *user_data,
    uint32_t action_id,
    const BlueprintValue *args,
    uint32_t arg_count,
    BlueprintValue *out_res);

typedef struct BlueprintVm
{
    Allocator *allocator;
    const BlueprintProgram *program;
    BlueprintVmState state;
    uint32_t pc;
    BlueprintValue registers[BLUEPRINT_MAX_REGISTERS];
    BlueprintValue variables[BLUEPRINT_MAX_VARIABLES];
    uint32_t variable_count;
    BlueprintActionHandler action_handler;
    void *action_user_data;
} BlueprintVm;

EngineResult blueprint_vm_init(
    BlueprintVm *vm,
    Allocator *allocator);

EngineResult blueprint_vm_cleanup(
    BlueprintVm *vm);

EngineResult blueprint_vm_load_program(
    BlueprintVm *vm,
    const BlueprintProgram *program);

EngineResult blueprint_vm_set_action_handler(
    BlueprintVm *vm,
    BlueprintActionHandler handler,
    void *user_data);

EngineResult blueprint_vm_step(
    BlueprintVm *vm);

EngineResult blueprint_vm_run(
    BlueprintVm *vm,
    uint32_t max_steps);

EngineResult blueprint_vm_reset(
    BlueprintVm *vm);

EngineResult blueprint_vm_set_register(
    BlueprintVm *vm,
    uint32_t reg_idx,
    BlueprintValue val);

EngineResult blueprint_vm_get_register(
    const BlueprintVm *vm,
    uint32_t reg_idx,
    BlueprintValue *out_val);

EngineResult blueprint_vm_set_variable(
    BlueprintVm *vm,
    uint32_t var_idx,
    BlueprintValue val);

EngineResult blueprint_vm_get_variable(
    const BlueprintVm *vm,
    uint32_t var_idx,
    BlueprintValue *out_val);

#endif
