#include "host/host_internal.h"
#include <stddef.h>

EcsWorld *host_internal_get_ecs_world(EngineHost *host)
{
    return (host != NULL && host->subsystems.has_ecs) ? &host->subsystems.ecs : NULL;
}

SceneManager *host_internal_get_scene_manager(EngineHost *host)
{
    return (host != NULL && host->has_scene_mgr) ? &host->scene_mgr : NULL;
}

EditorHistory *host_internal_get_history(EngineHost *host)
{
    return (host != NULL && host->has_history) ? &host->history : NULL;
}

EngineBootstrap *host_internal_get_bootstrap(EngineHost *host)
{
    return (host != NULL && host->has_bootstrap) ? &host->bootstrap : NULL;
}

EngineSubsystems *host_internal_get_subsystems(EngineHost *host)
{
    return (host != NULL && host->has_subsystems) ? &host->subsystems : NULL;
}
