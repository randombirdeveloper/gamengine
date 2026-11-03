#version 450

layout(location = 0) in vec3 world_position;
layout(location = 1) in vec4 surface_color;
layout(location = 2) in vec3 world_normal;
layout(location = 3) in vec2 surface_uv;
layout(set = 2, binding = 0) uniform sampler2D albedo;
layout(location = 0) out vec4 out_color;

void main()
{
    vec3 normal = length(world_normal) > 0.001 ? normalize(world_normal) : normalize(cross(dFdx(world_position), dFdy(world_position)));
    float diffuse = abs(dot(normal, normalize(vec3(0.4, 0.8, 0.4))));
    vec3 color = texture(albedo, surface_uv).rgb * surface_color.rgb * (0.28 + 0.72 * diffuse);
    out_color = vec4(color, surface_color.a);
}
