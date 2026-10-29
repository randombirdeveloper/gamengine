#version 450

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_uv_layer;
layout(location = 2) in vec4 in_color;

layout(location = 0) out vec3 out_uv_layer;
layout(location = 1) out vec4 out_color;

layout(set = 1, binding = 0) uniform CameraUbo {
    mat4 view;
    mat4 proj;
    mat4 view_proj;
    vec4 cam_pos_time;
} camera;

void main()
{
    out_uv_layer = in_uv_layer;
    out_color = in_color;
    gl_Position = camera.view_proj * vec4(in_position, 1.0);
}
