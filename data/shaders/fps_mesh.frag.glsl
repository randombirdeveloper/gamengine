#version 450

layout(location = 0) in vec3 world_position;
layout(location = 1) in vec4 surface_color;
layout(location = 0) out vec4 out_color;

void main()
{
    vec3 normal = normalize(cross(dFdx(world_position), dFdy(world_position)));
    float diffuse = abs(dot(normal, normalize(vec3(0.4, 0.8, 0.4))));
    vec3 color = surface_color.rgb * (0.28 + 0.72 * diffuse);
    out_color = vec4(color, surface_color.a);
}
