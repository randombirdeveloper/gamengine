#version 450

layout(location = 0) in vec3 in_tex_coord;

layout(location = 0) out vec4 out_frag_color;

layout(set = 2, binding = 0) uniform samplerCube cubemap_sampler;

void main()
{
    out_frag_color = texture(cubemap_sampler, in_tex_coord);
}
