#version 450

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;
layout(location = 3) in vec4 in_tangent;
layout(location = 0) out vec3 world_position;
layout(location = 1) out vec4 surface_color;
layout(location = 2) out vec3 world_normal;
layout(location = 3) out vec2 surface_uv;
layout(location = 4) out vec3 world_tangent;
layout(location = 5) out vec3 world_bitangent;
layout(set = 1, binding = 0) uniform ObjectData {
    mat4 view_projection;
    mat4 model;
    vec4 tint;
} object_data;

void main()
{
    vec4 world = object_data.model * vec4(in_position, 1.0);
    world_position = world.xyz;
    mat3 model_mat = mat3(object_data.model);
    vec3 n_raw = transpose(inverse(model_mat)) * in_normal;
    vec3 n = length(n_raw) > 0.0001 ? normalize(n_raw) : vec3(0.0, 0.0, 1.0);
    vec3 t_raw = model_mat * in_tangent.xyz;
    vec3 t_ortho = t_raw - n * dot(n, t_raw);
    vec3 helper = abs(n.y) > 0.99 ? vec3(1.0, 0.0, 0.0) : vec3(0.0, 1.0, 0.0);
    vec3 t = length(t_ortho) > 0.0001 ? normalize(t_ortho) : normalize(cross(helper, n));
    float sign_w = abs(in_tangent.w) > 0.0001 ? sign(in_tangent.w) : 1.0;
    world_normal = n;
    world_tangent = t;
    world_bitangent = normalize(cross(n, t)) * sign_w;
    surface_uv = in_uv;
    surface_color = object_data.tint;
    gl_Position = object_data.view_projection * world;
}

