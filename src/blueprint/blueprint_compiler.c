#include "blueprint/blueprint_compiler.h"
#include <string.h>

EngineResult blueprint_program_init(
    BlueprintProgram *program,
    Allocator *allocator)
{
    if (program == NULL || allocator == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(program, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintProgram));
    program->allocator = allocator;
    program->instruction_count = BLUEPRINT_U32_ZERO;
    program->variable_count = BLUEPRINT_U32_ZERO;
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_program_cleanup(
    BlueprintProgram *program)
{
    if (program == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(program, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintProgram));
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_program_emit(
    BlueprintProgram *program,
    BlueprintOpcode opcode,
    uint32_t reg_dst,
    uint32_t reg_src_a,
    uint32_t reg_src_b,
    BlueprintValue immediate)
{
    if (program == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (program->instruction_count >= BLUEPRINT_MAX_INSTRUCTIONS) {
        return ENGINE_RESULT_ERR_CAPACITY_EXCEEDED;
    }
    uint32_t idx = program->instruction_count;
    program->instructions[idx].opcode = opcode;
    program->instructions[idx].reg_dst = reg_dst;
    program->instructions[idx].reg_src_a = reg_src_a;
    program->instructions[idx].reg_src_b = reg_src_b;
    program->instructions[idx].immediate = immediate;
    program->instruction_count += BLUEPRINT_U32_ONE;
    return ENGINE_RESULT_OK;
}

static const BlueprintNode *find_entry_node(const BlueprintGraph *graph)
{
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < graph->node_count; ++i) {
        if (graph->nodes[i].kind == BLUEPRINT_NODE_KIND_EVENT) {
            return &graph->nodes[i];
        }
    }
    return NULL;
}

static const BlueprintConnection *find_exec_outgoing(
    const BlueprintGraph *graph,
    uint32_t node_id)
{
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < graph->connection_count; ++i) {
        const BlueprintConnection *c = &graph->connections[i];
        if (c->from_node_id == node_id) {
            const BlueprintNode *src_node = NULL;
            if (blueprint_graph_get_node_const(graph, c->from_node_id, &src_node) == ENGINE_RESULT_OK) {
                if (c->from_pin_idx < src_node->pin_count &&
                    src_node->pins[c->from_pin_idx].type == BLUEPRINT_PIN_TYPE_EXEC) {
                    return c;
                }
            }
        }
    }
    return NULL;
}

static uint32_t resolve_input_reg(
    const BlueprintGraph *graph,
    uint32_t node_id,
    uint32_t pin_idx,
    uint32_t fallback_reg)
{
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < graph->connection_count; ++i) {
        if (graph->connections[i].to_node_id == node_id &&
            graph->connections[i].to_pin_idx == pin_idx) {
            return graph->connections[i].from_node_id % BLUEPRINT_MAX_REGISTERS;
        }
    }
    return fallback_reg;
}

static EngineResult compile_node(
    const BlueprintGraph *graph,
    const BlueprintNode *node,
    BlueprintProgram *program)
{
    BlueprintValue imm_zero;
    memset(&imm_zero, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    uint32_t dst_reg = node->id % BLUEPRINT_MAX_REGISTERS;

    if (node->kind == BLUEPRINT_NODE_KIND_EVENT) {
        return blueprint_program_emit(program, BLUEPRINT_OP_NOP, dst_reg, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, imm_zero);
    }
    if (node->kind == BLUEPRINT_NODE_KIND_ACTION) {
        BlueprintValue imm_action;
        memset(&imm_action, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
        imm_action.type = BLUEPRINT_PIN_TYPE_INT;
        imm_action.as.val_i32 = (int32_t)node->sub_type;
        uint32_t src_a = resolve_input_reg(graph, node->id, BLUEPRINT_U32_ONE, BLUEPRINT_U32_ZERO);
        return blueprint_program_emit(program, BLUEPRINT_OP_CALL_ACTION, dst_reg, src_a, BLUEPRINT_U32_ZERO, imm_action);
    }
    if (node->kind == BLUEPRINT_NODE_KIND_MATH) {
        BlueprintOpcode math_op = BLUEPRINT_OP_ADD_F32;
        if (node->sub_type == BLUEPRINT_U32_ONE) {
            math_op = BLUEPRINT_OP_SUB_F32;
        } else if (node->sub_type == BLUEPRINT_U32_ONE + BLUEPRINT_U32_ONE) {
            math_op = BLUEPRINT_OP_MUL_F32;
        }
        uint32_t src_a = resolve_input_reg(graph, node->id, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO);
        uint32_t src_b = resolve_input_reg(graph, node->id, BLUEPRINT_U32_ONE, BLUEPRINT_U32_ONE);
        return blueprint_program_emit(program, math_op, dst_reg, src_a, src_b, imm_zero);
    }
    if (node->kind == BLUEPRINT_NODE_KIND_LOGIC) {
        uint32_t src_a = resolve_input_reg(graph, node->id, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO);
        uint32_t src_b = resolve_input_reg(graph, node->id, BLUEPRINT_U32_ONE, BLUEPRINT_U32_ONE);
        return blueprint_program_emit(program, BLUEPRINT_OP_CMP_EQ, dst_reg, src_a, src_b, imm_zero);
    }
    if (node->kind == BLUEPRINT_NODE_KIND_VARIABLE) {
        BlueprintValue imm_var;
        memset(&imm_var, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
        imm_var.type = BLUEPRINT_PIN_TYPE_INT;
        imm_var.as.val_i32 = (int32_t)node->sub_type;
        uint32_t src_a = resolve_input_reg(graph, node->id, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO);
        return blueprint_program_emit(program, BLUEPRINT_OP_SET_VAR, dst_reg, src_a, BLUEPRINT_U32_ZERO, imm_var);
    }
    return ENGINE_RESULT_OK;
}

EngineResult blueprint_compiler_compile(
    const BlueprintGraph *graph,
    BlueprintProgram *out_program)
{
    if (graph == NULL || out_program == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    EngineResult val_res = blueprint_graph_validate(graph);
    if (val_res != ENGINE_RESULT_OK) {
        return val_res;
    }
    Allocator *allocator = out_program->allocator;
    EngineResult init_res = blueprint_program_init(out_program, allocator);
    if (init_res != ENGINE_RESULT_OK) {
        return init_res;
    }
    for (uint32_t i = BLUEPRINT_U32_ZERO; i < graph->variable_count; ++i) {
        out_program->variables[i] = graph->variables[i];
    }
    out_program->variable_count = graph->variable_count;

    const BlueprintNode *current = find_entry_node(graph);
    uint32_t step_count = BLUEPRINT_U32_ZERO;
    while (current != NULL && step_count < BLUEPRINT_MAX_NODES) {
        EngineResult c_res = compile_node(graph, current, out_program);
        if (c_res != ENGINE_RESULT_OK) {
            return c_res;
        }
        const BlueprintConnection *exec_conn = find_exec_outgoing(graph, current->id);
        if (exec_conn == NULL) {
            break;
        }
        const BlueprintNode *next_node = NULL;
        if (blueprint_graph_get_node_const(graph, exec_conn->to_node_id, &next_node) != ENGINE_RESULT_OK) {
            break;
        }
        current = next_node;
        step_count += BLUEPRINT_U32_ONE;
    }

    BlueprintValue imm_halt;
    memset(&imm_halt, (int)BLUEPRINT_U32_ZERO, sizeof(BlueprintValue));
    return blueprint_program_emit(out_program, BLUEPRINT_OP_HALT, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, BLUEPRINT_U32_ZERO, imm_halt);
}
