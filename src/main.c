#include "../include/neslib.h"
#include "../include/dungeon.h"
#include "../include/player.h"
#include "../include/enemies.h"
#include "../include/audio.h"

#define STATE_TITLE    0
#define STATE_PLAYING  1
#define STATE_PAUSED   2
#define STATE_GAMEOVER 3
#define STATE_VICTORY  4

static unsigned char game_state = STATE_TITLE;
static unsigned char state_frame_counter = 0;

// Authentic NES Color Palettes
// BG Palettes: [0] UI/Font, [1] Stone Wall/Floor, [2] Water/Doors, [3] Chests/Traps
static const unsigned char PALETTE_BG[16] = {
    0x0F, 0x00, 0x10, 0x30, // Palette 0: Black, Dark Grey, Light Grey, White
    0x0F, 0x17, 0x27, 0x37, // Palette 1: Black, Dark Brown, Orange Flame, Bright Yellow
    0x0F, 0x02, 0x12, 0x22, // Palette 2: Black, Navy Blue, Aqua Blue, Sky Blue
    0x0F, 0x06, 0x16, 0x26  // Palette 3: Black, Dark Red, Ruby Red, Pink
};

// Sprite Palettes: [0] Hero Knight, [1] Monsters (Slime/Skeleton), [2] Items/Treasure, [3] Dragon Boss
static const unsigned char PALETTE_SPR[16] = {
    0x0F, 0x16, 0x28, 0x30, // Spr 0 (Hero): Red tunic, Gold helmet, Steel sword
    0x0F, 0x1A, 0x2A, 0x30, // Spr 1 (Enemies): Slime Green / Bone White
    0x0F, 0x06, 0x28, 0x30, // Spr 2 (Items): Red Heart, Gold Coin, White Sparkle
    0x0F, 0x06, 0x16, 0x27  // Spr 3 (Boss): Crimson Maroon, Flame Orange, Dark Scales
};

static void clear_screen(void) {
    vram_adr(0x2000);
    vram_fill(' ', 960); // Fill tile nametable with blank spaces
    vram_fill(0x00, 64); // Fill attribute table with palette 0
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

static void show_title_screen(void) {
    ppu_off();
    clear_screen();

    // Title Screen Layout
    vram_print_centered(4,  "--------------------------------");
    vram_print_centered(6,  "SHADOWS OF THE LABYRINTH");
    vram_print_centered(8,  "8-BIT NES ACTION RPG");
    vram_print_centered(10, "--------------------------------");

    vram_print_centered(14, "PRESS START TO EMBARK");

    vram_print_centered(18, "CONTROLS:");
    vram_print_centered(20, "D-PAD : MOVE HERO");
    vram_print_centered(22, "A / Z : SWORD ATTACK");
    vram_print_centered(24, "B / X : USE POTION");
    vram_print_centered(26, "START : PAUSE / RESUME");

    ppu_on_all();
    music_play(MUSIC_TITLE);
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

    vram_print_centered(6,  "--- VICTORY ACHIEVED! ---");
    vram_print_centered(9,  "THE GORGON DRAGON IS SLAIN");
    vram_print_centered(11, "PEACE RETURNS TO THE REALM");
    vram_print_centered(15, "CONGRATULATIONS HERO!");

    vram_print_centered(22, "PRESS START TO PLAY AGAIN");

    ppu_on_all();
    music_play(MUSIC_VICTORY);
}

static void start_new_game(void) {
    ppu_off();
    clear_screen();
    player_init();
    dungeon_init();
    dungeon_render_hud();
    dungeon_render_room();
    ppu_on_all();
    game_state = STATE_PLAYING;
}

void main(void) {
    unsigned char pad_new;

    // Load initial palettes
    pal_bg(PALETTE_BG);
    pal_spr(PALETTE_SPR);

    show_title_screen();

    // Infinite Main Game Loop (synchronized to 60Hz NMI)
    while (1) {
        ppu_wait_nmi();
        audio_update_frame();
        state_frame_counter++;

        pad_poll(0);
        pad_new = pad_trigger(0);

        // --------------------------------------------------------------------
        // STATE: TITLE SCREEN
        // --------------------------------------------------------------------
        if (game_state == STATE_TITLE) {
            oam_clear();
            if (pad_new & (PAD_START | PAD_A)) {
                start_new_game();
            }
        }
        // --------------------------------------------------------------------
        // STATE: ACTIVE GAMEPLAY
        // --------------------------------------------------------------------
        else if (game_state == STATE_PLAYING) {
            oam_clear();

            // Check Pause
            if (pad_new & PAD_START) {
                game_state = STATE_PAUSED;
                sfx_play(SFX_KEY_CHEST, 0);
            } else {
                // Game updates
                player_update();
                enemies_update();
                projectiles_update();
                item_drops_update();
                dungeon_update_tiles();

                if (dungeon_boss.active) {
                    boss_update();
                }

                // Render all entities to OAM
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
                // Check Victory (stepping on stairs in room 7)
                else if (current_room_id == 7 && !dungeon_boss.active) {
                    unsigned char t = dungeon_get_tile_at_pixel(hero.x + 8, hero.y + 8);
                    if (t == TILE_STAIRS) {
                        game_state = STATE_VICTORY;
                        show_victory_screen();
                    }
                }
            }
        }
        // --------------------------------------------------------------------
        // STATE: PAUSED
        // --------------------------------------------------------------------
        else if (game_state == STATE_PAUSED) {
            if (pad_new & PAD_START) {
                game_state = STATE_PLAYING;
            }
        }
        // --------------------------------------------------------------------
        // STATE: GAME OVER
        // --------------------------------------------------------------------
        else if (game_state == STATE_GAMEOVER) {
            oam_clear();
            if (pad_new & (PAD_START | PAD_A)) {
                show_title_screen();
                game_state = STATE_TITLE;
            }
        }
        // --------------------------------------------------------------------
        // STATE: VICTORY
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
