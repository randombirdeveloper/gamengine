#version 450

layout(location = 0) in vec3 world_position;
layout(location = 1) in vec4 surface_color;
layout(location = 2) in vec3 world_normal;
layout(location = 3) in vec2 surface_uv;
layout(set = 2, binding = 0) uniform sampler2D albedo;
layout(location = 0) out vec4 out_color;

void main()
{
    vec3 d_normal = cross(dFdx(world_position), dFdy(world_position));
    vec3 fallback_normal = length(d_normal) > 0.000001 ? normalize(d_normal) : vec3(0.0, 1.0, 0.0);
    vec3 normal = length(world_normal) > 0.001 ? normalize(world_normal) : fallback_normal;
    float diffuse = abs(dot(normal, normalize(vec3(0.4, 0.8, 0.4))));
    vec4 tex = texture(albedo, surface_uv);
    if (tex.a * surface_color.a < 0.001) {
        discard;
    }
    vec3 color = tex.rgb * surface_color.rgb * (0.28 + 0.72 * diffuse);
    out_color = vec4(color, tex.a * surface_color.a);
}
