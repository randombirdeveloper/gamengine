#version 450

layout(location = 0) in vec3 in_position;
layout(location = 0) out vec3 world_position;
layout(location = 1) out vec4 surface_color;
layout(set = 1, binding = 0) uniform ObjectData {
    mat4 view_projection;
    mat4 model;
    vec4 tint;
} object_data;

void main()
{
    vec4 world = object_data.model * vec4(in_position, 1.0);
    world_position = world.xyz;
    surface_color = object_data.tint;
    gl_Position = object_data.view_projection * world;
}
