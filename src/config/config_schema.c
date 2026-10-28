#include "config/config_schema.h"
#include <math.h>
#include "core/core_defs.h"

static bool is_valid_value_type(ConfigValueType type)
{
    return type >= CONFIG_VALUE_TYPE_BOOL && type <= CONFIG_VALUE_TYPE_ARRAY;
}

static bool value_satisfies_bounds(
    const ConfigValue *val,
    double min_bound,
    double max_bound)
{
    if (val->type == CONFIG_VALUE_TYPE_INT64) {
        double as_f64 = (double)val->int64_val;
        return as_f64 >= min_bound && as_f64 <= max_bound;
    }
    if (val->type == CONFIG_VALUE_TYPE_FLOAT64) {
        return !isnan(val->float64_val) && !isinf(val->float64_val) &&
               val->float64_val >= min_bound && val->float64_val <= max_bound;
    }
    if (val->type == CONFIG_VALUE_TYPE_VEC2 ||
        val->type == CONFIG_VALUE_TYPE_VEC3 ||
        val->type == CONFIG_VALUE_TYPE_VEC4) {
        for (size_t idx = INDEX_FIRST; idx < val->tuple_arity; idx += INDEX_STEP) {
            double elem = val->tuple_elems[idx];
            if (isnan(elem) || isinf(elem) || elem < min_bound || elem > max_bound) {
                return false;
            }
        }
        return true;
    }
    return true;
}

EngineResult config_schema_validate_ex(
    const ConfigStore *store,
    const ConfigFieldSchema *fields,
    size_t field_count,
    StringView *out_failed_key)
{
    if (out_failed_key != NULL) {
        *out_failed_key = string_view_empty();
    }
    if (store == NULL || (field_count > SIZE_ZERO && fields == NULL)) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    for (size_t idx = INDEX_FIRST; idx < field_count; idx += INDEX_STEP) {
        const ConfigFieldSchema *rule = &fields[idx];
        StringView key_view = string_view_from_cstr(rule->key_path);
        const ConfigValue *found = NULL;
        EngineResult st = ENGINE_RESULT_OK;

        if (string_view_is_empty(key_view) || !is_valid_value_type(rule->expected_type) ||
            isnan(rule->min_numeric_bound) || isnan(rule->max_numeric_bound) ||
            rule->min_numeric_bound > rule->max_numeric_bound) {
            return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
        }
        st = config_store_find(store, key_view, &found);
        if (st == ENGINE_RESULT_ERR_NOT_FOUND) {
            if (!rule->is_required) {
                continue;
            }
            if (out_failed_key != NULL) {
                *out_failed_key = key_view;
            }
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
        if (st != ENGINE_RESULT_OK) {
            return st;
        }
        if (found->type != rule->expected_type ||
            !value_satisfies_bounds(found, rule->min_numeric_bound, rule->max_numeric_bound)) {
            if (out_failed_key != NULL) {
                *out_failed_key = key_view;
            }
            return ENGINE_RESULT_ERR_CONFIG_SCHEMA_VIOLATION;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult config_schema_validate_section(
    const ConfigStore *store,
    const ConfigFieldSchema *fields,
    size_t field_count)
{
    return config_schema_validate_ex(store, fields, field_count, NULL);
}
