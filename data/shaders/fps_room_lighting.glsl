#define ROOM_LIGHT_COUNT 8
layout(set = 3, binding = 0) uniform RoomLighting {
    vec4 room_min[ROOM_LIGHT_COUNT];
    vec4 room_max[ROOM_LIGHT_COUNT];
    vec4 lamps[ROOM_LIGHT_COUNT];
    vec4 eye;
    vec4 response;
    vec4 flashlight_dir;
} lighting;

float evaluate_room_lamp(int room, vec3 position, vec3 normal)
{
    if (lighting.room_min[room].w <= 0.0) { return 0.0; }
    vec3 delta = lighting.lamps[room].xyz - position;
    float distance_sq = dot(delta, delta);
    float diffuse = abs(dot(normal, normalize(delta + vec3(0.00001))));
    float bounce = lighting.response.z;
    return lighting.lamps[room].w * lighting.response.x * mix(bounce, 1.0, diffuse) /
        (1.0 + lighting.response.y * distance_sq);
}

float evaluate_flashlight(vec3 position, vec3 normal)
{
    if (lighting.flashlight_dir.w <= 0.0) { return 0.0; }
    vec3 to_frag = position - lighting.eye.xyz;
    float dist_sq = dot(to_frag, to_frag);
    vec3 dir = normalize(to_frag + vec3(0.00001));
    float spot = dot(dir, normalize(lighting.flashlight_dir.xyz));
    if (spot < lighting.flashlight_dir.w) { return 0.0; }
    float cone = clamp((spot - lighting.flashlight_dir.w) / (1.0 - lighting.flashlight_dir.w), 0.0, 1.0);
    float diffuse = abs(dot(normal, dir));
    return cone * diffuse * lighting.response.x / (1.0 + lighting.response.y * 0.35 * dist_sq);
}

float room_lighting(vec3 position, vec3 normal)
{
    vec3 toward_eye = lighting.eye.xyz - position;
    float eye_dist = length(toward_eye);
    vec3 eye_dir = eye_dist > 0.0001 ? (toward_eye / eye_dist) : vec3(0.0, 1.0, 0.0);
    vec3 probe = position + eye_dir * min(lighting.response.w, eye_dist * 0.5);
    int nearest_room = -1;
    float nearest_dist_sq = lighting.response.w * lighting.response.w;
    for (int room = 0; room < ROOM_LIGHT_COUNT; ++room) {
        vec3 minimum = lighting.room_min[room].xyz;
        vec3 maximum = lighting.room_max[room].xyz;
        if (probe.x >= minimum.x && probe.x <= maximum.x && probe.z >= minimum.z && probe.z <= maximum.z) {
            return evaluate_room_lamp(room, position, normal) + evaluate_flashlight(position, normal);
        }
        float dx = max(max(minimum.x - probe.x, 0.0), probe.x - maximum.x);
        float dz = max(max(minimum.z - probe.z, 0.0), probe.z - maximum.z);
        float dist_sq = dx * dx + dz * dz;
        if (dist_sq <= nearest_dist_sq) {
            nearest_dist_sq = dist_sq;
            nearest_room = room;
        }
    }
    float base_light = nearest_room >= 0 ? evaluate_room_lamp(nearest_room, position, normal) : 0.0;
    return base_light + evaluate_flashlight(position, normal);
}
