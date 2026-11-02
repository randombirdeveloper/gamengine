#ifndef TEST_GAME_FPS_HUD_TEXTS_DEFS_H
#define TEST_GAME_FPS_HUD_TEXTS_DEFS_H
#define TEST_FPS_HUD_TEXTS_SUITE "fps_hud_texts"
#define TEST_FPS_HUD_TEXTS_CASE "locale_cache_and_paused_language_switch"
#define TEST_FPS_HUD_SCHEME "locales"
#define TEST_FPS_HUD_MANIFEST_FILE "locale_manifest.cfg"
#define TEST_FPS_HUD_MANIFEST_URI "@locales://locale_manifest.cfg"
#define TEST_FPS_HUD_EN_FILE "en-US.loc"
#define TEST_FPS_HUD_TR_FILE "tr-TR.loc"
#define TEST_FPS_HUD_HP_EN "HP:"
#define TEST_FPS_HUD_HP_TR "CAN:"
#define TEST_FPS_HUD_KNIFE_TR "BIÇAK"
#define TEST_FPS_HUD_TR "[fps.ui]\nhp = \"CAN:\"\nstand = \"AYAKTA\"\ncrouch = \"ÇÖMEL\"\nprone = \"YAT\"\nsneak = \"SESSİZ\"\nkills = \"ELİMİNE:\"\nscore = \"SKOR:\"\nammo = \"MERMİ:\"\nslash = \"/\"\nreloading = \"ŞARJÖR...\"\nmelee = \"YAKIN\"\nak47 = \"AK-47\"\np90 = \"P90\"\nglock = \"GLOCK\"\nknife = \"BIÇAK\"\nshotgun = \"SPAS-12\"\ncontrols_hint = \"[WASD]YÜRÜ [LMB]ATEŞ [R]ŞARJÖR [C]ÇÖMEL [Z]YAT [E]KAPI [ESC]DURAKLAT [F10]DİL\"\nvictory_title = \"GÖREV TAMAM\"\nvictory_sub = \"TEHDİTLER TEMİZLENDİ\"\ngameover_title = \"OYUN BİTTİ\"\ngameover_sub = \"YENİDEN BAŞLATMAK İÇİN [R]\"\npause_title = \"DURAKLATILDI\"\npause_resume = \"[ESC] DEVAM\"\npause_restart = \"[R] GÖREVİ YENİDEN BAŞLAT\"\npause_slots = \"[1-5] SİLAHLAR\"\n"
#define TEST_FPS_HUD_EN "[fps.ui]\nhp = \"HP:\"\nstand = \"STAND\"\ncrouch = \"CROUCH\"\nprone = \"PRONE\"\nsneak = \"SNEAK\"\nkills = \"KILLS:\"\nscore = \"SCORE:\"\nammo = \"AMMO:\"\nslash = \"/\"\nreloading = \"RELOADING...\"\nmelee = \"MELEE\"\nak47 = \"AK-47\"\np90 = \"P90\"\nglock = \"GLOCK\"\nknife = \"KNIFE\"\nshotgun = \"SPAS-12\"\ncontrols_hint = \"[WASD]MOVE [LMB]FIRE [R]RELOAD [C]CROUCH [Z]PRONE [E]DOOR [ESC]PAUSE [F10]LANGUAGE\"\nvictory_title = \"MISSION COMPLETE\"\nvictory_sub = \"ALL THREATS ELIMINATED\"\ngameover_title = \"GAME OVER\"\ngameover_sub = \"PRESS [R] TO RESTART\"\npause_title = \"PAUSED\"\npause_resume = \"[ESC] RESUME\"\npause_restart = \"[R] RESTART MISSION\"\npause_slots = \"[1-5] WEAPONS\"\n"
#define TEST_FPS_HUD_MANIFEST "[locales.registry]\nsupported_tags = [\"en-US\", \"tr-TR\"]\nprimary_fallback_tag = \"en-US\"\n\n[locale.en_US]\ntag = \"en-US\"\ndisplay_name_native = \"English (US)\"\ncatalog_uri = \"@locales://en-US.loc\"\nplural_rule = \"one_other\"\ntext_direction = \"ltr\"\nprimary_font_asset = \"ui.font.noto_sans_sdf\"\nunicode_ranges = [32, 126, 160, 255]\n\n[locale.tr_TR]\ntag = \"tr-TR\"\ndisplay_name_native = \"Türkçe (Türkiye)\"\ncatalog_uri = \"@locales://tr-TR.loc\"\nplural_rule = \"turkish_one_other\"\ntext_direction = \"ltr\"\nuppercase_dotted_i_mode = true\nprimary_font_asset = \"ui.font.noto_sans_sdf\"\nunicode_ranges = [32, 126, 160, 255, 286, 287, 304, 305, 350, 351]\n"
#endif
