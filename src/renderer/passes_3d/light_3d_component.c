#include "renderer/passes_3d/light_3d_component.h"
#include <string.h>

static const PropertyFieldDesc LIGHT_3D_FIELDS[] = {
    { FIELD_NAME_LIGHT_TYPE, PROPERTY_FIELD_UINT32, offsetof(Light3DComponent, type), sizeof(uint32_t) },
    { FIELD_NAME_LIGHT_COLOR, PROPERTY_FIELD_VEC3, offsetof(Light3DComponent, color), sizeof(Vec3) },
    { FIELD_NAME_LIGHT_INTENSITY, PROPERTY_FIELD_FLOAT32, offsetof(Light3DComponent, intensity), sizeof(float) },
    { FIELD_NAME_LIGHT_RANGE, PROPERTY_FIELD_FLOAT32, offsetof(Light3DComponent, range), sizeof(float) },
    { FIELD_NAME_LIGHT_INNER_CONE, PROPERTY_FIELD_FLOAT32, offsetof(Light3DComponent, inner_cone_angle), sizeof(float) },
    { FIELD_NAME_LIGHT_OUTER_CONE, PROPERTY_FIELD_FLOAT32, offsetof(Light3DComponent, outer_cone_angle), sizeof(float) },
    { FIELD_NAME_LIGHT_SHADOW_BIAS, PROPERTY_FIELD_FLOAT32, offsetof(Light3DComponent, shadow_bias), sizeof(float) },
    { FIELD_NAME_LIGHT_SHADOW_RES, PROPERTY_FIELD_UINT32, offsetof(Light3DComponent, shadow_map_resolution), sizeof(uint32_t) },
    { FIELD_NAME_CAST_SHADOWS, PROPERTY_FIELD_BOOL, offsetof(Light3DComponent, cast_shadows), sizeof(bool) }
};

static const ComponentReflectionDesc LIGHT_3D_DESC = {
    COMPONENT_NAME_LIGHT_3D,
    PASSES_3D_SCHEMA_VERSION_ONE,
    sizeof(Light3DComponent),
    _Alignof(Light3DComponent),
    LIGHT_3D_FIELDS,
    sizeof(LIGHT_3D_FIELDS) / sizeof(LIGHT_3D_FIELDS[PASSES_3D_INDEX_ZERO])
};

ENGINE_NODISCARD EngineResult light_3d_component_init(
    Light3DComponent *comp,
    uint32_t light_type)
{
    if (comp == NULL) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (light_type != LIGHT_3D_TYPE_DIRECTIONAL &&
        light_type != LIGHT_3D_TYPE_POINT &&
        light_type != LIGHT_3D_TYPE_SPOT) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(comp, (int)PASSES_3D_U32_ZERO, sizeof(Light3DComponent));
    comp->type = light_type;
    comp->color = vec3_create(PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE, PASSES_3D_FLOAT_ONE);
    comp->intensity = PASSES_3D_DEFAULT_LIGHT_INTENSITY;
    comp->range = PASSES_3D_DEFAULT_LIGHT_RANGE;
    comp->inner_cone_angle = PASSES_3D_DEFAULT_SPOT_INNER;
    comp->outer_cone_angle = PASSES_3D_DEFAULT_SPOT_OUTER;
    comp->cast_shadows = false;
    comp->shadow_bias = PASSES_3D_DEFAULT_SHADOW_BIAS;
    comp->shadow_map_resolution = PASSES_3D_DEFAULT_SHADOW_RES;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult light_3d_component_set_color(
    Light3DComponent *comp,
    Vec3 color,
    float intensity)
{
    if (comp == NULL || intensity < PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->color = color;
    comp->intensity = intensity;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult light_3d_component_set_range(
    Light3DComponent *comp,
    float range)
{
    if (comp == NULL || range < PASSES_3D_FLOAT_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->range = range;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult light_3d_component_set_spot_angles(
    Light3DComponent *comp,
    float inner_rad,
    float outer_rad)
{
    if (comp == NULL || inner_rad < PASSES_3D_FLOAT_ZERO || outer_rad < inner_rad) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->inner_cone_angle = inner_rad;
    comp->outer_cone_angle = outer_rad;
    return ENGINE_RESULT_OK;
}

ENGINE_NODISCARD EngineResult light_3d_component_set_shadows(
    Light3DComponent *comp,
    bool cast_shadows,
    float bias,
    uint32_t resolution)
{
    if (comp == NULL || bias < PASSES_3D_FLOAT_ZERO || resolution == PASSES_3D_U32_ZERO) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    comp->cast_shadows = cast_shadows;
    comp->shadow_bias = bias;
    comp->shadow_map_resolution = resolution;
    return ENGINE_RESULT_OK;
}

const ComponentReflectionDesc *light_3d_component_get_reflection_desc(void)
{
    return &LIGHT_3D_DESC;
}
