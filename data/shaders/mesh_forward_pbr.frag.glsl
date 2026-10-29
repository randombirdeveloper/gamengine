#version 450

layout(location = 0) in vec3 in_world_pos;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;

layout(location = 0) out vec4 out_frag_color;

layout(set = 1, binding = 0) uniform SceneLightingUbo {
    vec4 ambient_color;
    vec4 dir_light_dir;
    vec4 dir_light_color;
    mat4 dir_light_matrix;
    uint point_light_count;
    uint pad0;
    uint pad1;
    uint pad2;
} lighting;

layout(set = 1, binding = 1) uniform MaterialUbo {
    vec4 base_color_factor;
    float roughness;
    float metallic;
    float alpha_cutoff;
    float pad;
} material;

layout(set = 2, binding = 0) uniform sampler2D albedo_map;

void main()
{
    vec4 albedo = texture(albedo_map, in_uv) * material.base_color_factor;
    if (albedo.a < material.alpha_cutoff) {
        discard;
    }
    vec3 N = normalize(in_normal);
    vec3 L = normalize(-lighting.dir_light_dir.xyz);
    float NdotL = max(dot(N, L), 0.0);
    vec3 diffuse = albedo.rgb * lighting.dir_light_color.rgb * NdotL;
    vec3 ambient = albedo.rgb * lighting.ambient_color.rgb;
    out_frag_color = vec4(ambient + diffuse, albedo.a);
}
