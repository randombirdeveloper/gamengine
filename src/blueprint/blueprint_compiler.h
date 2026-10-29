#ifndef BLUEPRINT_COMPILER_H
#define BLUEPRINT_COMPILER_H

#include "blueprint/blueprint_graph.h"

typedef struct BlueprintProgram
{
    Allocator *allocator;
    uint32_t instruction_count;
    BlueprintInstruction instructions[BLUEPRINT_MAX_INSTRUCTIONS];
    uint32_t variable_count;
    BlueprintVariable variables[BLUEPRINT_MAX_VARIABLES];
} BlueprintProgram;

EngineResult blueprint_program_init(
    BlueprintProgram *program,
    Allocator *allocator);

EngineResult blueprint_program_cleanup(
    BlueprintProgram *program);

EngineResult blueprint_program_emit(
    BlueprintProgram *program,
    BlueprintOpcode opcode,
    uint32_t reg_dst,
    uint32_t reg_src_a,
    uint32_t reg_src_b,
    BlueprintValue immediate);

EngineResult blueprint_compiler_compile(
    const BlueprintGraph *graph,
    BlueprintProgram *out_program);

#endif
