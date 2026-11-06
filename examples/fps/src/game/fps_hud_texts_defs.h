#ifndef GAME_FPS_HUD_TEXTS_DEFS_H
#define GAME_FPS_HUD_TEXTS_DEFS_H

#define FPS_HUD_TEXT_CAPACITY 256U
#define FPS_HUD_LOCALE_EN "en-US"
#define FPS_HUD_LOCALE_TR "tr-TR"
#define FPS_HUD_LOCALE_KEYS {\
    "fps.ui.hp","fps.ui.stand","fps.ui.crouch","fps.ui.prone","fps.ui.sneak",\
    "fps.ui.kills","fps.ui.score","fps.ui.ammo","fps.ui.slash","fps.ui.reloading",\
    "fps.ui.melee","fps.ui.ak47","fps.ui.p90","fps.ui.glock","fps.ui.knife",\
    "fps.ui.shotgun","fps.ui.sniper","fps.ui.controls_hint","fps.ui.victory_title","fps.ui.victory_sub",\
    "fps.ui.gameover_title","fps.ui.gameover_sub","fps.ui.pause_title","fps.ui.pause_resume",\
    "fps.ui.pause_restart","fps.ui.pause_slots",\
    "fps.ui.no_mag","fps.ui.noise",\
    "fps.ui.menu_resume","fps.ui.menu_restart","fps.ui.menu_settings","fps.ui.menu_help","fps.ui.menu_back",\
    "fps.ui.menu_lang_en","fps.ui.menu_lang_tr",\
    "fps.ui.menu_scale_100","fps.ui.menu_scale_125","fps.ui.menu_scale_150",\
    "fps.ui.act_move","fps.ui.act_look","fps.ui.act_sprint","fps.ui.act_jump",\
    "fps.ui.act_fire","fps.ui.act_reload","fps.ui.act_interact","fps.ui.act_crouch",\
    "fps.ui.act_prone","fps.ui.act_weapons","fps.ui.act_grenade","fps.ui.act_flash",\
    "fps.ui.act_trick","fps.ui.act_pause","fps.ui.act_lang","fps.ui.act_restart",\
    "fps.ui.act_menu_nav","fps.ui.act_menu_select",\
    "fps.ui.act_aim","fps.ui.act_zoom","fps.ui.act_breath","fps.ui.headshot",\
    "fps.ui.landing_new_game","fps.ui.landing_continue","fps.ui.landing_load_game",\
    "fps.ui.landing_exit","fps.ui.landing_slot_empty","fps.ui.landing_slot_title", "fps.ui.menu_save"\
}

typedef enum FpsHudTextId {
    FPS_HUD_HP,
    FPS_HUD_STAND,
    FPS_HUD_CROUCH,
    FPS_HUD_PRONE,
    FPS_HUD_SNEAK,
    FPS_HUD_KILLS,
    FPS_HUD_SCORE,
    FPS_HUD_AMMO,
    FPS_HUD_SLASH,
    FPS_HUD_RELOADING,
    FPS_HUD_MELEE,
    FPS_HUD_AK47,
    FPS_HUD_P90,
    FPS_HUD_GLOCK,
    FPS_HUD_KNIFE,
    FPS_HUD_SHOTGUN,
    FPS_HUD_SNIPER,
    FPS_HUD_CONTROLS_HINT,
    FPS_HUD_VICTORY_TITLE,
    FPS_HUD_VICTORY_SUB,
    FPS_HUD_GAMEOVER_TITLE,
    FPS_HUD_GAMEOVER_SUB,
    FPS_HUD_PAUSE_TITLE,
    FPS_HUD_PAUSE_RESUME,
    FPS_HUD_PAUSE_RESTART,
    FPS_HUD_PAUSE_SLOTS,
    FPS_HUD_NO_MAG,
    FPS_HUD_NOISE,
    FPS_HUD_MENU_RESUME,
    FPS_HUD_MENU_RESTART,
    FPS_HUD_MENU_SETTINGS,
    FPS_HUD_MENU_HELP,
    FPS_HUD_MENU_BACK,
    FPS_HUD_MENU_LANG_EN,
    FPS_HUD_MENU_LANG_TR,
    FPS_HUD_MENU_SCALE_100,
    FPS_HUD_MENU_SCALE_125,
    FPS_HUD_MENU_SCALE_150,
    FPS_HUD_ACT_MOVE,
    FPS_HUD_ACT_LOOK,
    FPS_HUD_ACT_SPRINT,
    FPS_HUD_ACT_JUMP,
    FPS_HUD_ACT_FIRE,
    FPS_HUD_ACT_RELOAD,
    FPS_HUD_ACT_INTERACT,
    FPS_HUD_ACT_CROUCH,
    FPS_HUD_ACT_PRONE,
    FPS_HUD_ACT_WEAPONS,
    FPS_HUD_ACT_GRENADE,
    FPS_HUD_ACT_FLASH,
    FPS_HUD_ACT_TRICK,
    FPS_HUD_ACT_PAUSE,
    FPS_HUD_ACT_LANG,
    FPS_HUD_ACT_RESTART,
    FPS_HUD_ACT_MENU_NAV,
    FPS_HUD_ACT_MENU_SELECT,
    FPS_HUD_ACT_AIM,
    FPS_HUD_ACT_ZOOM,
    FPS_HUD_ACT_BREATH,
    FPS_HUD_HEADSHOT,
    FPS_HUD_LANDING_NEW_GAME,
    FPS_HUD_LANDING_CONTINUE,
    FPS_HUD_LANDING_LOAD_GAME,
    FPS_HUD_LANDING_EXIT,
    FPS_HUD_LANDING_SLOT_EMPTY,
    FPS_HUD_LANDING_SLOT_TITLE,
    FPS_HUD_MENU_SAVE,
    FPS_HUD_TEXT_COUNT
} FpsHudTextId;

#endif
