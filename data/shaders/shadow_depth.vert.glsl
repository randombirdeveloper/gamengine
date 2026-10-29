#version 450

layout(location = 0) in vec3 in_position;

layout(set = 1, binding = 0) uniform LightUbo {
    mat4 light_view_proj;
} light;

layout(set = 1, binding = 1) uniform ObjectUbo {
    mat4 model;
    mat4 normal_matrix;
    vec4 custom_params;
} object;

void main()
{
    gl_Position = light.light_view_proj * object.model * vec4(in_position, 1.0);
}
