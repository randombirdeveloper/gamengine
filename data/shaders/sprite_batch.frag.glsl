#version 450

layout(location = 0) in vec3 in_uv_layer;
layout(location = 1) in vec4 in_color;

layout(location = 0) out vec4 out_frag_color;

layout(set = 2, binding = 0) uniform sampler2DArray tex_sampler;

void main()
{
    vec4 tex_color = texture(tex_sampler, in_uv_layer);
    out_frag_color = tex_color * in_color;
}
