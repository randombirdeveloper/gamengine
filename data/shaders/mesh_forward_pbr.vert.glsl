#version 450

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec4 in_tangent;
layout(location = 3) in vec2 in_uv;

layout(location = 0) out vec3 out_world_pos;
layout(location = 1) out vec3 out_normal;
layout(location = 2) out vec2 out_uv;

layout(set = 1, binding = 0) uniform CameraUbo {
    mat4 view;
    mat4 proj;
    mat4 view_proj;
    vec4 cam_pos_time;
} camera;

layout(set = 1, binding = 1) uniform ObjectUbo {
    mat4 model;
    mat4 normal_matrix;
    vec4 custom_params;
} object;

void main()
{
    vec4 world_pos = object.model * vec4(in_position, 1.0);
    out_world_pos = world_pos.xyz;
    out_normal = normalize(mat3(object.normal_matrix) * in_normal);
    out_uv = in_uv;
    gl_Position = camera.view_proj * world_pos;
}
