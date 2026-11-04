#version 450
layout(location = 0) in vec3 in_position;
layout(location = 1) in vec2 in_uv;
layout(location = 2) in vec4 in_color;
layout(location = 0) out vec2 out_uv;
layout(location = 1) out vec4 out_color;
layout(set = 1, binding = 0) uniform UiUniforms {
    mat4 projection;
} ui_data;
void main()
{
    out_uv = in_uv;
    out_color = in_color;
    gl_Position = ui_data.projection * vec4(in_position, 1.0);
}