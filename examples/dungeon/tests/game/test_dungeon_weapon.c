#include "game/test_dungeon_weapon.h"
#include "core/core_defs.h"
#include "framework/test_assertions.h"
#include "game/dungeon_defs.h"
#include "game/dungeon_weapon.h"
#include "game/test_dungeon_weapon_defs.h"

static void test_dungeon_weapon_init_and_upgrade(TestCaseContext *ctx)
{
    DungeonWeapon weapon = {0};
    TEST_CHECK_OK(ctx, dungeon_weapon_init(&weapon));
    TEST_CHECK_U32_EQ(ctx, weapon.tier, DUNGEON_WEAPON_TIER_DAGGER);
    TEST_CHECK_U32_EQ(ctx, weapon.level, DUNGEON_U32_ONE);
    TEST_CHECK_TRUE(ctx, weapon.base_damage == DUNGEON_DAMAGE_DAGGER);
    TEST_CHECK_TRUE(ctx, weapon.reach == DUNGEON_REACH_DAGGER);

    TEST_CHECK_TRUE(ctx, dungeon_weapon_can_upgrade(&weapon, TEST_WEAPON_SAMPLE_GOLD));
    TEST_CHECK_FALSE(ctx, dungeon_weapon_can_upgrade(&weapon, TEST_WEAPON_LOW_GOLD));

    TEST_CHECK_OK(ctx, dungeon_weapon_upgrade(&weapon));
    TEST_CHECK_U32_EQ(ctx, weapon.tier, DUNGEON_WEAPON_TIER_SWORD);
    TEST_CHECK_TRUE(ctx, weapon.base_damage == DUNGEON_DAMAGE_SWORD);

    TEST_CHECK_OK(ctx, dungeon_weapon_upgrade(&weapon));
    TEST_CHECK_U32_EQ(ctx, weapon.tier, DUNGEON_WEAPON_TIER_AXE);
    TEST_CHECK_TRUE(ctx, weapon.base_damage == DUNGEON_DAMAGE_AXE);

    TEST_CHECK_OK(ctx, dungeon_weapon_upgrade(&weapon));
    TEST_CHECK_U32_EQ(ctx, weapon.tier, DUNGEON_WEAPON_TIER_GREATSWORD);

    TEST_CHECK_OK(ctx, dungeon_weapon_upgrade(&weapon));
    TEST_CHECK_U32_EQ(ctx, weapon.tier, DUNGEON_WEAPON_TIER_WARHAMMER);
    TEST_CHECK_TRUE(ctx, weapon.base_damage == DUNGEON_DAMAGE_WARHAMMER);

    TEST_CHECK_FALSE(ctx, dungeon_weapon_can_upgrade(&weapon, TEST_WEAPON_SAMPLE_GOLD));
    TEST_CHECK_RESULT(ctx, dungeon_weapon_upgrade(&weapon), ENGINE_RESULT_ERR_CAPACITY_EXCEEDED);
}

static void test_dungeon_weapon_enchant_and_glow(TestCaseContext *ctx)
{
    DungeonWeapon weapon = {0};
    TEST_CHECK_OK(ctx, dungeon_weapon_init(&weapon));

    TEST_CHECK_OK(ctx, dungeon_weapon_set_enchantment(&weapon, DUNGEON_ENCHANT_FIRE));
    TEST_CHECK_U32_EQ(ctx, weapon.enchantment, DUNGEON_ENCHANT_FIRE);
    float total_dmg = dungeon_weapon_get_total_damage(&weapon);
    TEST_CHECK_TRUE(ctx, total_dmg == (DUNGEON_DAMAGE_DAGGER + DUNGEON_ENCHANT_BONUS_FIRE));

    Vec4 fire_glow = dungeon_weapon_get_glow_color(&weapon);
    TEST_CHECK_TRUE(ctx, fire_glow.x == DUNGEON_GLOW_FIRE_R);
    TEST_CHECK_TRUE(ctx, fire_glow.y == DUNGEON_GLOW_FIRE_G);

    TEST_CHECK_OK(ctx, dungeon_weapon_set_enchantment(&weapon, DUNGEON_ENCHANT_ICE));
    Vec4 ice_glow = dungeon_weapon_get_glow_color(&weapon);
    TEST_CHECK_TRUE(ctx, ice_glow.z == DUNGEON_GLOW_ICE_B);

    TEST_CHECK_OK(ctx, dungeon_weapon_set_enchantment(&weapon, DUNGEON_ENCHANT_LIGHTNING));
    TEST_CHECK_TRUE(ctx, dungeon_weapon_get_total_damage(&weapon) == (DUNGEON_DAMAGE_DAGGER + DUNGEON_ENCHANT_BONUS_LIGHTNING));

    TEST_CHECK_OK(ctx, dungeon_weapon_set_enchantment(&weapon, DUNGEON_ENCHANT_POISON));
    TEST_CHECK_OK(ctx, dungeon_weapon_set_enchantment(&weapon, DUNGEON_ENCHANT_VOID));
    TEST_CHECK_TRUE(ctx, dungeon_weapon_get_total_damage(&weapon) == (DUNGEON_DAMAGE_DAGGER + DUNGEON_ENCHANT_BONUS_VOID));

    StringView tier_key = dungeon_weapon_get_tier_locale_key(DUNGEON_WEAPON_TIER_DAGGER);
    TEST_CHECK_TRUE(ctx, string_view_equals(tier_key, string_view_from_cstr(DUNGEON_LOCALE_WEAPON_DAGGER)));

    StringView enchant_key = dungeon_weapon_get_enchant_locale_key(DUNGEON_ENCHANT_FIRE);
    TEST_CHECK_TRUE(ctx, string_view_equals(enchant_key, string_view_from_cstr(DUNGEON_LOCALE_ENCHANT_FIRE)));
}

static void test_dungeon_weapon_invalid_args(TestCaseContext *ctx)
{
    DungeonWeapon weapon = {0};
    TEST_CHECK_RESULT(ctx, dungeon_weapon_init(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_weapon_upgrade(NULL), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_weapon_set_enchantment(NULL, DUNGEON_ENCHANT_FIRE), ENGINE_RESULT_ERR_INVALID_ARGUMENT);
    TEST_CHECK_RESULT(ctx, dungeon_weapon_set_enchantment(&weapon, TEST_WEAPON_INVALID_ENCHANT), ENGINE_RESULT_ERR_INVALID_ARGUMENT);

    TEST_CHECK_FALSE(ctx, dungeon_weapon_can_upgrade(NULL, TEST_WEAPON_SAMPLE_GOLD));
    TEST_CHECK_TRUE(ctx, dungeon_weapon_get_total_damage(NULL) == DUNGEON_F32_ZERO);
}

static const TestCaseDesc k_dungeon_weapon_cases[] = {
    {TEST_CASE_DUNGEON_WEAPON_UPGRADE, test_dungeon_weapon_init_and_upgrade},
    {TEST_CASE_DUNGEON_WEAPON_ENCHANT, test_dungeon_weapon_enchant_and_glow},
    {TEST_CASE_DUNGEON_WEAPON_INVALID_ARGS, test_dungeon_weapon_invalid_args}};

void test_dungeon_weapon_register_suite(TestRunner *runner)
{
    TestSuiteDesc suite = {0};
    suite.suite_name = TEST_DUNGEON_WEAPON_SUITE_NAME;
    suite.cases = k_dungeon_weapon_cases;
    suite.case_count = sizeof(k_dungeon_weapon_cases) / sizeof(k_dungeon_weapon_cases[INDEX_FIRST]);
    test_runner_register_suite(runner, &suite);
}
