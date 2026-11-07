#version 450
layout(location = 0) in vec3 world_position;
layout(location = 1) in vec4 surface_color;
layout(location = 2) in vec3 world_normal;
layout(location = 3) in vec2 surface_uv;
layout(set = 2, binding = 0) uniform sampler2D albedo;
layout(location = 0) out vec4 out_color;

vec3 palette(float heat, int mode)
{
    if (mode == 0) { return vec3(heat); }
    if (mode == 1) { return vec3(1.0 - heat); }
    if (mode == 2) { return vec3(0.04, heat, 0.08) * heat; }
    if (mode == 3) { return mix(vec3(heat), vec3(1.0, 0.06, 0.01), smoothstep(0.65, 0.9, heat)); }
    vec3 cold = mix(vec3(0.015, 0.035, 0.09), vec3(0.06, 0.23, 0.42), smoothstep(0.0, 0.5, heat));
    vec3 hot = mix(vec3(0.82, 0.12, 0.015), vec3(1.0, 0.82, 0.12), smoothstep(0.55, 0.85, heat));
    hot = mix(hot, vec3(1.0, 0.98, 0.74), smoothstep(0.85, 1.0, heat));
    return mix(cold, hot, smoothstep(0.4, 0.6, heat));
}

void main()
{
    vec4 tex = texture(albedo, surface_uv);
    if (tex.a < 0.001) { discard; }
    vec3 d_normal = cross(dFdx(world_position), dFdy(world_position));
    vec3 fallback_normal = length(d_normal) > 0.000001 ? normalize(d_normal) : vec3(0.0, 1.0, 0.0);
    vec3 normal = length(world_normal) > 0.001 ? normalize(world_normal) : fallback_normal;
    float detail = dot(tex.rgb, vec3(0.299, 0.587, 0.114));
    float contour = abs(dot(normal, normalize(vec3(0.4, 0.8, 0.4))));
    float heat = clamp(surface_color.r + (detail - 0.5) * 0.18 + (contour - 0.5) * 0.15, 0.0, 1.0);
    vec3 thermal = palette(heat, int(surface_color.g + 0.5));
    out_color = vec4(mix(tex.rgb * (0.28 + 0.72 * contour), thermal, surface_color.b), 1.0);
}
