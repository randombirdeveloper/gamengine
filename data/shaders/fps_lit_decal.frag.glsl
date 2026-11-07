#version 450
#extension GL_GOOGLE_include_directive : require
#include "fps_room_lighting.glsl"

layout(location = 0) in vec3 world_position;
layout(location = 1) in vec4 surface_color;
layout(location = 2) in vec3 world_normal;
layout(location = 3) in vec2 surface_uv;
layout(location = 4) in vec3 world_tangent;
layout(location = 5) in vec3 world_bitangent;
layout(set = 2, binding = 0) uniform sampler2D albedo;
layout(set = 2, binding = 1) uniform sampler2D normal_height;
layout(location = 0) out vec4 out_color;

void main()
{
    vec4 tex = texture(albedo, surface_uv);
    float alpha = tex.a * surface_color.a;
    if (alpha < 0.001) {
        discard;
    }
    vec3 d_normal = cross(dFdx(world_position), dFdy(world_position));
    vec3 fallback_normal = length(d_normal) > 0.000001 ? normalize(d_normal) : vec3(0.0, 1.0, 0.0);
    vec3 n = length(world_normal) > 0.001 ? normalize(world_normal) : fallback_normal;
    vec3 helper = abs(n.y) > 0.99 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
    vec3 ortho_t = world_tangent - n * dot(n, world_tangent);
    vec3 t = length(ortho_t) > 0.001 ? normalize(ortho_t) : normalize(cross(helper, n));
    vec3 b = length(world_bitangent) > 0.001 ? normalize(world_bitangent) : normalize(cross(n, t));
    vec4 nh = texture(normal_height, surface_uv);
    vec2 ts_xy = (nh.xy - vec2(127.0 / 255.0)) * 4.5;
    float ts_z = max(nh.z * 2.0 - 1.0, 0.1);
    vec3 ts_normal = normalize(vec3(ts_xy, ts_z));
    vec3 perturbed_normal = normalize(t * ts_normal.x + b * ts_normal.y + n * ts_normal.z);
    vec3 world_light = normalize(vec3(0.4, 0.8, 0.4));
    vec3 rim_light = normalize(t * 0.58 + b * 0.42 + n * 0.69);
    float base_diffuse = abs(dot(n, world_light));
    float slope_delta = dot(perturbed_normal - n, rim_light);
    float cavity_depth = clamp(1.0 - nh.a, 0.0, 1.0);
    float cavity_occlusion = 1.0 - 0.55 * (cavity_depth * cavity_depth);
    float shade = clamp((0.28 + 0.72 * base_diffuse) * cavity_occlusion + 0.65 * slope_delta, 0.05, 1.40);
    vec3 color = tex.rgb * surface_color.rgb * shade;
    out_color = vec4(color * room_lighting(world_position, n), alpha);
}
