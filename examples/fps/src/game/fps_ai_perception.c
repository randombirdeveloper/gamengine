#include "game/fps_ai_perception.h"
#include <math.h>
#include <string.h>
#include "math/math_defs.h"

static void fps_ai_perception_populate_default_tuning(
    FpsAiPerceptionTuning *tuning)
{
    tuning->horizontal_fov_deg = FPS_AI_DEFAULT_H_FOV_DEG;
    tuning->vertical_fov_deg = FPS_AI_DEFAULT_V_FOV_DEG;
    tuning->sight_range = FPS_AI_DEFAULT_SIGHT_RANGE;
    tuning->hearing_range = FPS_AI_DEFAULT_HEARING_RANGE;
    tuning->wall_sound_damping = FPS_AI_DEFAULT_WALL_DAMPING;
    tuning->memory_duration_sec = FPS_AI_DEFAULT_MEMORY_TIME;
    tuning->attack_range = FPS_AI_DEFAULT_ATTACK_RANGE;
    tuning->retreat_health_threshold = FPS_AI_DEFAULT_RETREAT_HEALTH;
    tuning->stagger_duration_sec = FPS_AI_DEFAULT_STAGGER_TIME;
}

EngineResult fps_ai_perception_init(
    FpsAiPerceptionAgent *agent,
    uint32_t agent_id)
{
    if (!agent) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(agent, MATH_ZERO_I32, sizeof(*agent));
    agent->agent_id = agent_id;
    agent->state = FPS_AI_STATE_IDLE;
    agent->forward_dir = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32);
    agent->current_health_ratio = MATH_ONE_F32;
    fps_ai_perception_populate_default_tuning(&agent->tuning);
    return ENGINE_RESULT_OK;
}

EngineResult fps_ai_perception_init_with_tuning(
    FpsAiPerceptionAgent *agent,
    uint32_t agent_id,
    const FpsAiPerceptionTuning *tuning)
{
    if (!agent || !tuning) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    memset(agent, MATH_ZERO_I32, sizeof(*agent));
    agent->agent_id = agent_id;
    agent->state = FPS_AI_STATE_IDLE;
    agent->forward_dir = vec3_create(MATH_ZERO_F32, MATH_ZERO_F32, MATH_ONE_F32);
    agent->current_health_ratio = MATH_ONE_F32;
    agent->tuning = *tuning;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ai_perception_set_sleep(
    FpsAiPerceptionAgent *agent,
    bool is_sleeping)
{
    if (!agent) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    agent->is_sleeping = is_sleeping;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ai_perception_submit_sound(
    FpsAiPerceptionAgent *agent,
    const FpsAiStimulus *stimulus)
{
    if (!agent || !stimulus) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (agent->is_sleeping || agent->state == FPS_AI_STATE_DEAD || !stimulus->sound_active) {
        return ENGINE_RESULT_OK;
    }
    float dist = vec3_distance(agent->eye_position, stimulus->sound_origin);
    float damping_factor = MATH_ONE_F32 - (agent->tuning.wall_sound_damping * (float)stimulus->wall_obstructions);
    if (damping_factor < MATH_ZERO_F32) {
        damping_factor = MATH_ZERO_F32;
    }
    float effective_loudness = stimulus->sound_loudness * damping_factor;
    float hearing_cutoff = agent->tuning.hearing_range * effective_loudness;
    if (dist <= hearing_cutoff) {
        agent->investigate_pos = stimulus->sound_origin;
        if (agent->state == FPS_AI_STATE_IDLE || agent->state == FPS_AI_STATE_PATROL) {
            agent->state = FPS_AI_STATE_INVESTIGATE;
        } else if (agent->state == FPS_AI_STATE_SEARCH) {
            agent->memory_timer = agent->tuning.memory_duration_sec;
            agent->last_seen_target_pos = stimulus->sound_origin;
        }
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ai_perception_update(
    FpsAiPerceptionAgent *agent,
    Vec3 target_pos,
    float delta_time,
    FpsAiRaycastOccludedFn raycast_fn,
    void *user_context)
{
    if (!agent) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    if (agent->is_sleeping || agent->state == FPS_AI_STATE_DEAD) {
        return ENGINE_RESULT_OK;
    }
    if (agent->state == FPS_AI_STATE_STAGGER) {
        agent->state_timer -= delta_time;
        if (agent->state_timer <= MATH_ZERO_F32) {
            if (agent->current_health_ratio <= agent->tuning.retreat_health_threshold) {
                agent->state = FPS_AI_STATE_RETREAT;
            } else {
                agent->state = FPS_AI_STATE_CHASE;
            }
        }
        return ENGINE_RESULT_OK;
    }

    Vec3 to_target = vec3_sub(target_pos, agent->eye_position);
    float dist = vec3_length(to_target);
    bool seen = false;
    float effective_sight = (agent->is_in_dark && !agent->is_frenzy) ?
        MATH_ZERO_F32 : agent->tuning.sight_range;

    if (dist <= effective_sight && dist > MATH_EPSILON_F32) {
        Vec3 dir_norm = vec3_scale(to_target, MATH_ONE_F32 / dist);
        Vec3 fwd_2d = vec3_normalize(vec3_create(agent->forward_dir.x, MATH_ZERO_F32, agent->forward_dir.z));
        Vec3 dir_2d = vec3_normalize(vec3_create(dir_norm.x, MATH_ZERO_F32, dir_norm.z));
        float dot_h = vec3_dot(fwd_2d, dir_2d);
        float half_h_rad = (agent->tuning.horizontal_fov_deg * MATH_HALF_F32) * MATH_DEG_TO_RAD_F32;
        float cos_half_h = cosf(half_h_rad);

        float half_v_rad = (agent->tuning.vertical_fov_deg * MATH_HALF_F32) * MATH_DEG_TO_RAD_F32;
        float max_sin_v = sinf(half_v_rad);
        float pitch_sin = fabsf(dir_norm.y);

        if (dot_h >= cos_half_h && pitch_sin <= max_sin_v) {
            bool occluded = false;
            if (raycast_fn) {
                occluded = raycast_fn(agent->eye_position, target_pos, user_context);
            }
            seen = !occluded;
        }
    }

    agent->has_line_of_sight = seen;
    if (seen) {
        agent->last_seen_target_pos = target_pos;
        agent->memory_timer = agent->tuning.memory_duration_sec;
    } else if (agent->memory_timer > MATH_ZERO_F32) {
        agent->memory_timer -= delta_time;
    }

    if (agent->current_health_ratio <= agent->tuning.retreat_health_threshold) {
        agent->state = FPS_AI_STATE_RETREAT;
    } else if (agent->has_line_of_sight) {
        if (dist <= agent->tuning.attack_range) {
            agent->state = FPS_AI_STATE_ATTACK;
        } else {
            agent->state = FPS_AI_STATE_CHASE;
        }
    } else if (agent->memory_timer > MATH_ZERO_F32) {
        agent->state = FPS_AI_STATE_SEARCH;
    } else if (agent->state == FPS_AI_STATE_CHASE || agent->state == FPS_AI_STATE_SEARCH ||
               agent->state == FPS_AI_STATE_ATTACK) {
        agent->state = FPS_AI_STATE_PATROL;
    }

    return ENGINE_RESULT_OK;
}

EngineResult fps_ai_perception_apply_damage(
    FpsAiPerceptionAgent *agent,
    float damage_ratio)
{
    if (!agent) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    agent->current_health_ratio -= damage_ratio;
    if (agent->current_health_ratio <= MATH_ZERO_F32) {
        agent->current_health_ratio = MATH_ZERO_F32;
        agent->state = FPS_AI_STATE_DEAD;
        agent->has_line_of_sight = false;
        agent->memory_timer = MATH_ZERO_F32;
    } else {
        agent->state = FPS_AI_STATE_STAGGER;
        agent->state_timer = agent->tuning.stagger_duration_sec;
    }
    return ENGINE_RESULT_OK;
}

EngineResult fps_ai_perception_set_darkness(
    FpsAiPerceptionAgent *agent,
    bool is_in_dark)
{
    if (!agent) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    agent->is_in_dark = is_in_dark;
    return ENGINE_RESULT_OK;
}

EngineResult fps_ai_perception_set_frenzy(
    FpsAiPerceptionAgent *agent,
    bool is_frenzy)
{
    if (!agent) {
        return ENGINE_RESULT_ERR_INVALID_ARGUMENT;
    }
    agent->is_frenzy = is_frenzy;
    if (is_frenzy && agent->state != FPS_AI_STATE_DEAD && agent->state != FPS_AI_STATE_STAGGER) {
        agent->state = FPS_AI_STATE_CHASE;
    }
    return ENGINE_RESULT_OK;
}

bool fps_ai_perception_is_frenzy(
    const FpsAiPerceptionAgent *agent)
{
    return agent ? agent->is_frenzy : false;
}

float fps_ai_perception_get_speed_multiplier(
    const FpsAiPerceptionAgent *agent)
{
    if (!agent || !agent->is_frenzy) {
        return MATH_ONE_F32;
    }
    return FPS_AI_FRENZY_SPEED_MULT;
}

float fps_ai_perception_get_damage_multiplier(
    const FpsAiPerceptionAgent *agent)
{
    if (!agent || !agent->is_frenzy) {
        return MATH_ONE_F32;
    }
    return FPS_AI_FRENZY_DAMAGE_MULT;
}

uint32_t fps_ai_perception_get_state(
    const FpsAiPerceptionAgent *agent)
{
    return agent ? agent->state : FPS_AI_STATE_IDLE;
}
