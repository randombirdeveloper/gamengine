#version 450

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_uv;
layout(location = 3) in uvec4 in_joints;
layout(location = 4) in vec4 in_weights;

layout(location = 0) out vec3 world_position;
layout(location = 1) out vec4 surface_color;
layout(location = 2) out vec3 world_normal;
layout(location = 3) out vec2 surface_uv;

layout(set = 1, binding = 0) uniform ObjectData {
    mat4 view_projection;
    mat4 model;
    vec4 tint;
    mat4 bone_palette[64];
} object_data;

void main()
{
    mat4 skin_matrix = in_weights.x * object_data.bone_palette[in_joints.x] +
                       in_weights.y * object_data.bone_palette[in_joints.y] +
                       in_weights.z * object_data.bone_palette[in_joints.z] +
                       in_weights.w * object_data.bone_palette[in_joints.w];

    vec4 local_pos = skin_matrix * vec4(in_position, 1.0);
    vec4 world = object_data.model * local_pos;
    world_position = world.xyz;

    mat3 normal_matrix = mat3(object_data.model) * mat3(skin_matrix);
    vec3 n_raw = normal_matrix * in_normal;
    world_normal = normalize(length(n_raw) > 0.0001 ? n_raw : vec3(0.0, 1.0, 0.0));

    surface_uv = in_uv;
    surface_color = object_data.tint;
    gl_Position = object_data.view_projection * world;
}
