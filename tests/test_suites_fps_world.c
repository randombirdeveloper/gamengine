#include "test_suites_fps_world.h"
#include "game/test_fps_surface_query.h"
#include "game/test_fps_hospital_props.h"
#include "game/test_fps_level_settings.h"
#include "game/test_fps_monster_world.h"
#include "game/test_fps_hospital_geometry.h"
#include "game/test_fps_hospital_motion.h"
#include "game/test_fps_monster.h"
#include "game/test_fps_hospital.h"

void test_suites_fps_world_register(TestRunner *runner)
{
    test_fps_surface_query_register_suite(runner);
    test_fps_hospital_props_register_suite(runner);
    test_fps_level_settings_register_suite(runner);
    test_fps_monster_world_register_suite(runner);
    test_fps_hospital_geometry_register_suite(runner);
    test_fps_hospital_motion_register_suite(runner);
    test_fps_monster_register_suite(runner);
    test_fps_hospital_register_suite(runner);
}
