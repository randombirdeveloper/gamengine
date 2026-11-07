#version 450
#extension GL_GOOGLE_include_directive : require
#include "fps_room_lighting.glsl"
layout(location = 0) in vec3 world_position;
layout(location = 1) in vec4 surface_color;
layout(location = 2) in vec3 world_normal;
layout(location = 3) in vec2 surface_uv;
layout(set = 2, binding = 0) uniform sampler2D albedo;
layout(location = 0) out vec4 out_color;

void main()
{
    vec4 tex = texture(albedo, surface_uv);
    if (tex.a < 0.001) { discard; }
    if (surface_color.a > 1.0) {
        out_color = vec4(tex.rgb * surface_color.rgb, 1.0);
        return;
    }
    vec3 d_normal = cross(dFdx(world_position), dFdy(world_position));
    vec3 fallback_normal = normalize(length(d_normal) > 0.000001 ? d_normal : vec3(0.0, 1.0, 0.0));
    vec3 normal = normalize(length(world_normal) > 0.001 ? world_normal : fallback_normal);
    out_color = vec4(tex.rgb * surface_color.rgb * room_lighting(world_position, normal), tex.a);
}
