#version 450

layout(location = 0) in vec3 in_position;

layout(location = 0) out vec3 out_tex_coord;

layout(set = 1, binding = 0) uniform CameraUbo {
    mat4 view;
    mat4 proj;
    mat4 view_proj;
    vec4 cam_pos_time;
} camera;

void main()
{
    out_tex_coord = in_position;
    mat4 rot_view = mat4(mat3(camera.view));
    vec4 pos = camera.proj * rot_view * vec4(in_position, 1.0);
    gl_Position = pos.xyww;
}
