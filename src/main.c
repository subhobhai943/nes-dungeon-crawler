#include "../include/neslib.h"
#include "../include/dungeon.h"
#include "../include/player.h"
#include "../include/enemies.h"
#include "../include/audio.h"

#define STATE_TITLE        0
#define STATE_INTRO_STORY  1
#define STATE_PLAYING      2
#define STATE_PAUSED       3
#define STATE_FLOOR_CLEAR  4
#define STATE_GAMEOVER     5
#define STATE_VICTORY      6

static unsigned char game_state = STATE_TITLE;
static unsigned char story_step = 0;
static unsigned char story_timer = 0;

// Palettes
static const unsigned char PALETTE_BG[16] = {
    0x0F, 0x00, 0x10, 0x30, // Palette 0: Black, Dark Grey, Light Grey, White
    0x0F, 0x17, 0x27, 0x37, // Palette 1: Black, Dark Brown, Orange Flame, Bright Yellow
    0x0F, 0x02, 0x12, 0x22, // Palette 2: Black, Navy Blue, Aqua Blue, Sky Blue
    0x0F, 0x06, 0x16, 0x26  // Palette 3: Black, Dark Red, Ruby Red, Pink
};

static const unsigned char PALETTE_SPR[16] = {
    0x0F, 0x16, 0x28, 0x30, // Spr 0 (Hero): Red tunic, Gold helmet, Steel sword
    0x0F, 0x1A, 0x2A, 0x30, // Spr 1 (Monsters): Slime Green / Bone White
    0x0F, 0x06, 0x28, 0x30, // Spr 2 (Items): Red Heart, Gold Coin, White Sparkle
    0x0F, 0x06, 0x16, 0x27  // Spr 3 (Boss): Crimson Maroon, Flame Orange, Dark Scales
};

static void clear_screen(void) {
    vram_adr(0x2000);
    vram_fill(' ', 960);
    vram_fill(0x00, 64);
}

static void vram_print_centered(unsigned char y, const char *str) {
    unsigned char len = 0;
    const char *p = str;
    while (*p++) len++;
    vram_adr(NTADR_A((32 - len) / 2, y));
    while (*str) {
        vram_put(*str++);
    }
}

static void vram_print_at(unsigned char x, unsigned char y, const char *str) {
    vram_adr(NTADR_A(x, y));
    while (*str) {
        vram_put(*str++);
    }
}

static void show_title_screen(void) {
    ppu_off();
    clear_screen();

    // Title Logo & Crest
    vram_print_centered(2,  "================================");
    vram_print_centered(4,  "*  SHADOWS OF THE LABYRINTH  *");
    vram_print_centered(6,  "8-BIT NES ACTION RPG - V1.0.1");
    vram_print_centered(8,  "================================");

    vram_print_centered(12, "PRESS START TO EMBARK");

    vram_print_centered(16, "CONTROLS:");
    vram_print_centered(18, "D-PAD / WASD : MOVE HERO");
    vram_print_centered(20, "A / Z / SPACE : SWORD ATTACK");
    vram_print_centered(22, "B / X         : USE POTION");
    vram_print_centered(24, "START / ENTER : INVENTORY MENU");

    vram_print_centered(27, "(C) 2026 8-BIT LABYRINTH GUILD");

    ppu_on_all();
    music_play(MUSIC_TITLE);
}

static void show_intro_story(void) {
    ppu_off();
    clear_screen();

    vram_print_centered(3,  "--- PROLOGUE: THE CURSE ---");

    vram_print_centered(7,  "THE REALM OF VALORIA HAS");
    vram_print_centered(9,  "FALLEN INTO DEEP DARKNESS.");

    vram_print_centered(13, "THE GORGON SHADOW DRAGON HAS");
    vram_print_centered(15, "LOCKED THE ANCIENT RELICS IN");
    vram_print_centered(17, "THREE PERILOUS LABYRINTHS.");

    vram_print_centered(21, "CONQUER THE 3 DUNGEON FLOORS,");
    vram_print_centered(23, "UPGRADE THY BLADE AND ARMOR!");

    vram_print_centered(27, "PRESS START TO DESCEND...");

    ppu_on_all();
    music_play(MUSIC_STORY_INTRO);
}

static void show_inventory_screen(void) {
    ppu_off();
    clear_screen();

    vram_print_centered(2,  "=== HERO INVENTORY ===");

    // Weapons
    vram_print_at(3, 5, "WEAPON:");
    if (hero.weapon_tier == WEAPON_FLAME_EXCALIBUR) {
        vram_print_at(12, 5, "FLAME EXCALIBUR");
    } else if (hero.weapon_tier == WEAPON_SILVER_BLADE) {
        vram_print_at(12, 5, "SILVER BLADE");
    } else {
        vram_print_at(12, 5, "IRON SWORD");
    }

    // Armor / Outfit
    vram_print_at(3, 8, "ARMOR :");
    if (hero.armor_tier == ARMOR_DRAGON_GOLD) {
        vram_print_at(12, 8, "GOLD DRAGON ARMOR");
    } else if (hero.armor_tier == ARMOR_PALADIN_STEEL) {
        vram_print_at(12, 8, "STEEL PALADIN SUIT");
    } else {
        vram_print_at(12, 8, "CRIMSON TUNIC");
    }

    // Relics & Tokens
    vram_print_at(3, 11, "BOOTS :");
    vram_print_at(12, 11, hero.has_swift_boots ? "SWIFT WINGS (2X SPD)" : "LEATHER BOOTS");

    vram_print_at(3, 14, "VALOR :");
    vram_print_at(12, 14, hero.has_valor_token ? "SACRED TOKEN (+2 HP)" : "NONE");

    // Stats
    vram_print_at(3, 18, "POTIONS :");
    vram_put('0' + hero.potions);

    vram_print_at(3, 20, "KEYS    :");
    vram_put('0' + hero.keys);

    vram_print_at(3, 22, "GOLD    :");
    vram_put('0' + (hero.gold / 1000) % 10);
    vram_put('0' + (hero.gold / 100) % 10);
    vram_put('0' + (hero.gold / 10) % 10);
    vram_put('0' + (hero.gold % 10));

    vram_print_centered(26, "PRESS START TO RESUME");

    ppu_on_all();
}

static void show_floor_clear_screen(void) {
    ppu_off();
    clear_screen();

    vram_print_centered(4,  "*** FLOOR CONQUERED! ***");

    if (current_floor == 0) {
        vram_print_centered(8,  "THE SKELETON KING HAS FALLEN!");
        vram_print_centered(12, "DESCENDING INTO:");
        vram_print_centered(14, "[ FLOOR 2: MAGMA CATACOMBS ]");
        vram_print_centered(18, "NEW PERILS & LAVA AWAIT!");
    } else if (current_floor == 1) {
        vram_print_centered(8,  "THE MAGMA GOLEM IS CRUSHED!");
        vram_print_centered(12, "DESCENDING INTO:");
        vram_print_centered(14, "[ FLOOR 3: DRAGON SANCTUM ]");
        vram_print_centered(18, "PREPARE FOR THE FINAL DUEL!");
    }

    vram_print_centered(24, "PRESS START TO ENTER FLOOR");

    ppu_on_all();
    music_play(MUSIC_FLOOR_CLEAR);
}

static void show_gameover_screen(void) {
    ppu_off();
    clear_screen();

    vram_print_centered(8,  "--- GAME OVER ---");
    vram_print_centered(12, "YOUR QUEST ENDED IN RUINS");
    vram_print_centered(14, "THE LABYRINTH CLAIMS ALL");
    vram_print_centered(20, "PRESS START TO RETRY");

    ppu_on_all();
    music_play(MUSIC_GAMEOVER);
}

static void show_victory_screen(void) {
    ppu_off();
    clear_screen();

    vram_print_centered(4,  "*** VICTORY ACHIEVED! ***");
    vram_print_centered(7,  "THE GORGON DRAGON IS SLAIN!");
    vram_print_centered(9,  "PEACE RETURNS TO VALORIA!");

    vram_print_centered(13, "=== QUEST SUMMARY ===");
    vram_print_centered(15, "ALL 3 LABYRINTHS CONQUERED");
    vram_print_centered(17, "LEGENDARY ARSENAL UNLOCKED");
    vram_print_centered(19, "CONGRATULATIONS HERO!");

    vram_print_centered(25, "PRESS START TO PLAY AGAIN");

    ppu_on_all();
    music_play(MUSIC_VICTORY);
}

static void start_game(void) {
    ppu_off();
    clear_screen();
    player_init();
    dungeon_init();
    ppu_on_all();
    game_state = STATE_PLAYING;
}

void main(void) {
    unsigned char pad_new;

    pal_bg(PALETTE_BG);
    pal_spr(PALETTE_SPR);
    audio_init();

    show_title_screen();

    while (1) {
        ppu_wait_nmi();
        audio_update_frame();

        pad_poll(0);
        pad_new = pad_trigger(0);

        // --------------------------------------------------------------------
        // STATE 0: TITLE SCREEN
        // --------------------------------------------------------------------
        if (game_state == STATE_TITLE) {
            oam_clear();
            if (pad_new & (PAD_START | PAD_A)) {
                game_state = STATE_INTRO_STORY;
                show_intro_story();
            }
        }
        // --------------------------------------------------------------------
        // STATE 1: INTRO STORY CUTSCENE
        // --------------------------------------------------------------------
        else if (game_state == STATE_INTRO_STORY) {
            oam_clear();
            if (pad_new & (PAD_START | PAD_A)) {
                start_game();
            }
        }
        // --------------------------------------------------------------------
        // STATE 2: ACTIVE GAMEPLAY
        // --------------------------------------------------------------------
        else if (game_state == STATE_PLAYING) {
            oam_clear();

            // Pause / Inventory
            if (pad_new & PAD_START) {
                game_state = STATE_PAUSED;
                show_inventory_screen();
                sfx_play(SFX_KEY_CHEST, 0);
            } else {
                player_update();
                enemies_update();
                projectiles_update();
                item_drops_update();
                dungeon_update_tiles();

                if (dungeon_boss.active) {
                    boss_update();
                }

                player_render();
                enemies_render();
                projectiles_render();
                item_drops_render();

                if (dungeon_boss.active) {
                    boss_render();
                }

                // Check Game Over
                if (hero.hp == 0) {
                    game_state = STATE_GAMEOVER;
                    show_gameover_screen();
                }
                // Check Floor Clear / Victory (stepping on stairs in room 5)
                else if (current_room_id == 5 && !dungeon_boss.active) {
                    unsigned char t = dungeon_get_tile_at_pixel(hero.x + 8, hero.y + 8);
                    if (t == TILE_STAIRS) {
                        if (current_floor < TOTAL_FLOORS - 1) {
                            game_state = STATE_FLOOR_CLEAR;
                            show_floor_clear_screen();
                        } else {
                            game_state = STATE_VICTORY;
                            show_victory_screen();
                        }
                    }
                }
            }
        }
        // --------------------------------------------------------------------
        // STATE 3: PAUSED / INVENTORY
        // --------------------------------------------------------------------
        else if (game_state == STATE_PAUSED) {
            if (pad_new & PAD_START) {
                ppu_off();
                dungeon_render_hud();
                dungeon_render_room();
                ppu_on_all();
                game_state = STATE_PLAYING;
            }
        }
        // --------------------------------------------------------------------
        // STATE 4: FLOOR CLEAR TRANSITION
        // --------------------------------------------------------------------
        else if (game_state == STATE_FLOOR_CLEAR) {
            oam_clear();
            if (pad_new & (PAD_START | PAD_A)) {
                ppu_off();
                clear_screen();
                dungeon_load_floor(current_floor + 1);
                hero.x = 120;
                hero.y = 130;
                ppu_on_all();
                game_state = STATE_PLAYING;
            }
        }
        // --------------------------------------------------------------------
        // STATE 5: GAME OVER
        // --------------------------------------------------------------------
        else if (game_state == STATE_GAMEOVER) {
            oam_clear();
            if (pad_new & (PAD_START | PAD_A)) {
                show_title_screen();
                game_state = STATE_TITLE;
            }
        }
        // --------------------------------------------------------------------
        // STATE 6: VICTORY
        // --------------------------------------------------------------------
        else if (game_state == STATE_VICTORY) {
            oam_clear();
            if (pad_new & (PAD_START | PAD_A)) {
                show_title_screen();
                game_state = STATE_TITLE;
            }
        }
    }
}
