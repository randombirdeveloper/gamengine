#ifndef GAME_FPS_HUD_TEXTS_DEFS_H
#define GAME_FPS_HUD_TEXTS_DEFS_H

#define FPS_HUD_TEXT_CAPACITY 256U
#define FPS_HUD_LOCALE_EN "en-US"
#define FPS_HUD_LOCALE_TR "tr-TR"
#define FPS_HUD_LOCALE_KEYS {"fps.ui.hp","fps.ui.stand","fps.ui.crouch","fps.ui.prone","fps.ui.sneak","fps.ui.kills","fps.ui.score","fps.ui.ammo","fps.ui.slash","fps.ui.reloading","fps.ui.melee","fps.ui.ak47","fps.ui.p90","fps.ui.glock","fps.ui.knife","fps.ui.shotgun","fps.ui.controls_hint","fps.ui.victory_title","fps.ui.victory_sub","fps.ui.gameover_title","fps.ui.gameover_sub","fps.ui.pause_title","fps.ui.pause_resume","fps.ui.pause_restart","fps.ui.pause_slots"}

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
    FPS_HUD_CONTROLS_HINT,
    FPS_HUD_VICTORY_TITLE,
    FPS_HUD_VICTORY_SUB,
    FPS_HUD_GAMEOVER_TITLE,
    FPS_HUD_GAMEOVER_SUB,
    FPS_HUD_PAUSE_TITLE,
    FPS_HUD_PAUSE_RESUME,
    FPS_HUD_PAUSE_RESTART,
    FPS_HUD_PAUSE_SLOTS,
    FPS_HUD_TEXT_COUNT
} FpsHudTextId;

#endif
