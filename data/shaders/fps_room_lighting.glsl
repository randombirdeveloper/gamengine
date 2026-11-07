#define ROOM_LIGHT_COUNT 8
layout(set = 3, binding = 0) uniform RoomLighting {
    vec4 room_min[ROOM_LIGHT_COUNT];
    vec4 room_max[ROOM_LIGHT_COUNT];
    vec4 lamps[ROOM_LIGHT_COUNT];
    vec4 eye;
    vec4 response;
} lighting;

float room_lighting(vec3 position, vec3 normal)
{
    vec3 toward_eye = lighting.eye.xyz - position;
    vec3 probe = position + normalize(toward_eye + vec3(0.00001)) * lighting.response.w;
    for (int room = 0; room < ROOM_LIGHT_COUNT; ++room) {
        vec3 minimum = lighting.room_min[room].xyz;
        vec3 maximum = lighting.room_max[room].xyz;
        if (probe.x < minimum.x || probe.x > maximum.x || probe.z < minimum.z || probe.z > maximum.z) { continue; }
        if (lighting.room_min[room].w <= 0.0) { return 0.0; }
        vec3 delta = lighting.lamps[room].xyz - position;
        float distance_sq = dot(delta, delta);
        float diffuse = abs(dot(normal, normalize(delta + vec3(0.00001))));
        float bounce = lighting.response.z;
        return lighting.lamps[room].w * lighting.response.x * mix(bounce, 1.0, diffuse) /
            (1.0 + lighting.response.y * distance_sq);
    }
    return 0.0;
}
