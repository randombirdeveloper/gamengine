#ifndef RENDERER_PASSES_3D_LIGHT_3D_COMPONENT_H
#define RENDERER_PASSES_3D_LIGHT_3D_COMPONENT_H

#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "renderer/passes_3d/passes_3d_defs.h"
#include "scene/scene_defs.h"

typedef struct Light3DComponent {
    uint32_t type;
    Vec3 color;
    float intensity;
    float range;
    float inner_cone_angle;
    float outer_cone_angle;
    bool cast_shadows;
    float shadow_bias;
    uint32_t shadow_map_resolution;
} Light3DComponent;

ENGINE_NODISCARD EngineResult light_3d_component_init(
    Light3DComponent *comp,
    uint32_t light_type);

ENGINE_NODISCARD EngineResult light_3d_component_set_color(
    Light3DComponent *comp,
    Vec3 color,
    float intensity);

ENGINE_NODISCARD EngineResult light_3d_component_set_range(
    Light3DComponent *comp,
    float range);

ENGINE_NODISCARD EngineResult light_3d_component_set_spot_angles(
    Light3DComponent *comp,
    float inner_rad,
    float outer_rad);

ENGINE_NODISCARD EngineResult light_3d_component_set_shadows(
    Light3DComponent *comp,
    bool cast_shadows,
    float bias,
    uint32_t resolution);

const ComponentReflectionDesc *light_3d_component_get_reflection_desc(void);

#endif
