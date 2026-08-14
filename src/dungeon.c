#include "../include/neslib.h"
#include "../include/dungeon.h"
#include "../include/player.h"
#include "../include/enemies.h"
#include "../include/audio.h"

unsigned char current_floor = 0;
unsigned char current_room_id = 0;
unsigned char room_tiles[ROOM_ROWS][ROOM_COLS];
unsigned char spike_state = 0;
static unsigned char spike_timer = 0;

// Metatile definitions (4 8x8 tiles per 16x16 metatile)
static const unsigned char METATILE_GFX[12][4] = {
    { 0x88, 0x88, 0x88, 0x88 }, // 0: FLOOR
    { 0x90, 0x90, 0x90, 0x90 }, // 1: WALL
    { 0xAB, 0xAB, 0xAB, 0xAB }, // 2: WATER / LAVA
    { 0x98, 0x99, 0x9A, 0x9B }, // 3: LOCKED DOOR
    { 0x9C, 0x9D, 0x9E, 0x9F }, // 4: OPEN DOOR
    { 0xA0, 0xA1, 0xA0, 0xA1 }, // 5: CHEST CLOSED
    { 0xA2, 0xA3, 0xA2, 0xA3 }, // 6: CHEST OPEN
    { 0xA4, 0xA4, 0xA4, 0xA4 }, // 7: POT
    { 0xA6, 0xA6, 0xA6, 0xA6 }, // 8: SPIKES IN
    { 0xA8, 0xA9, 0xA8, 0xA9 }, // 9: STAIRS
    { 0x93, 0x93, 0x90, 0x90 }, // 10: TORCH
    { 0x8B, 0x8B, 0x8B, 0x8B }  // 11: ALTAR
};

// Floor Names
static const char *FLOOR_NAMES[3] = {
    "FORSAKEN CRYPTS",
    "MAGMA CATACOMBS",
    "DRAGON SANCTUM"
};

const char* dungeon_get_floor_name(unsigned char floor_id) {
    if (floor_id >= 3) floor_id = 2;
    return FLOOR_NAMES[floor_id];
}

// Handcrafted 6-Chamber Layouts for Floor 1, Floor 2, and Floor 3
static const unsigned char ROOM_TEMPLATES[6][ROOM_ROWS][ROOM_COLS] = {
    // Room 0: Entrance Hall (Exits: East, South)
    {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,7,0,0,0,0,0,0,0,0,7,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
        {1,0,0,7,0,0,0,0,0,0,0,0,7,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,10,0,0,0,0,0,4,4,0,0,0,0,0,10,1},
        {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1}
    },
    // Room 1: Armory (Exits: West, North)
    {
        {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1},
        {1,10,0,0,0,0,0,4,4,0,0,0,0,0,10,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,1,1,0,0,5,0,0,1,1,0,0,0,1},
        {1,0,0,1,1,0,0,0,0,0,1,1,0,0,0,1},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,1,1,0,0,0,0,0,1,1,0,0,0,1},
        {1,0,0,1,1,0,0,7,7,0,1,1,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    },
    // Room 2: Trap Gauntlet (Exits: North, East)
    {
        {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1},
        {1,10,0,0,0,0,0,4,4,0,0,0,0,0,10,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,8,8,0,0,0,0,0,8,8,0,0,0,1},
        {1,0,0,8,8,0,0,5,0,0,8,8,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
        {1,0,0,8,8,0,0,0,0,0,8,8,0,0,0,1},
        {1,0,0,8,8,0,0,0,0,0,8,8,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    },
    // Room 3: Library & Locked Gate (Exits: South, West)
    {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
        {1,0,0,1,1,1,0,0,0,0,1,1,1,0,0,1},
        {1,0,0,1,1,1,0,0,0,0,1,1,1,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {3,0,0,0,0,0,0,5,0,0,0,0,0,0,0,1},
        {3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,1,1,1,0,0,0,0,1,1,1,0,0,1},
        {1,0,0,1,1,1,0,7,7,0,1,1,1,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,10,0,0,0,0,0,4,4,0,0,0,0,0,10,1},
        {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1}
    },
    // Room 4: Sunken Tomb / Vault (Exits: West, North)
    {
        {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1},
        {1,10,0,0,0,0,0,4,4,0,0,0,0,0,10,1},
        {1,0,2,2,0,0,0,0,0,0,0,0,2,2,0,1},
        {1,0,2,2,0,0,0,5,0,0,0,0,2,2,0,1},
        {1,0,0,0,0,2,2,2,2,2,2,0,0,0,0,1},
        {4,0,0,0,0,2,0,0,0,0,2,0,0,0,0,1},
        {4,0,0,0,0,2,0,0,0,0,2,0,0,0,0,1},
        {1,0,0,0,0,2,2,2,2,2,2,0,0,0,0,1},
        {1,0,2,2,0,0,0,7,7,0,0,0,2,2,0,1},
        {1,0,2,2,0,0,0,0,0,0,0,0,2,2,0,1},
        {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
    },
    // Room 5: Boss Chamber (Exits: East, South)
    {
        {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
        {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
        {1,0,0,1,1,0,0,0,0,0,0,1,1,0,0,1},
        {1,0,0,1,1,0,0,0,0,0,0,1,1,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
        {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
        {1,0,0,1,1,0,0,0,0,0,0,1,1,0,0,1},
        {1,0,0,1,1,0,0,0,0,0,0,1,1,0,0,1},
        {1,10,0,0,0,0,0,4,4,0,0,0,0,0,10,1},
        {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1}
    }
};

void dungeon_init(void) {
    current_floor = 0;
    current_room_id = 0;
    spike_state = 0;
    spike_timer = 0;
    dungeon_load_floor(0);
}

void dungeon_load_floor(unsigned char floor_id) {
    if (floor_id >= TOTAL_FLOORS) floor_id = TOTAL_FLOORS - 1;
    current_floor = floor_id;

    // Apply Floor Palette
    if (current_floor == 1) {
        // Magma Catacombs: Fiery Red & Orange
        pal_col(1, 0x17); pal_col(2, 0x27); pal_col(3, 0x37);
    } else if (current_floor == 2) {
        // Dragon Citadel: Obsidian Violet & Gold
        pal_col(1, 0x06); pal_col(2, 0x16); pal_col(3, 0x27);
    } else {
        // Crypt: Slate Grey & Green
        pal_col(1, 0x00); pal_col(2, 0x10); pal_col(3, 0x30);
    }

    dungeon_load_room(0);
}

void dungeon_load_room(unsigned char room_id) {
    unsigned char r, c;
    if (room_id >= ROOMS_PER_FLOOR) room_id = 0;
    current_room_id = room_id;

    for (r = 0; r < ROOM_ROWS; r++) {
        for (c = 0; c < ROOM_COLS; c++) {
            room_tiles[r][c] = ROOM_TEMPLATES[room_id][r][c];
        }
    }

    enemies_clear();

    if (room_id == 5) {
        // Boss Chamber
        if (current_floor == 0) boss_spawn(BOSS_SKELETON_KING);
        else if (current_floor == 1) boss_spawn(BOSS_MAGMA_GOLEM);
        else boss_spawn(BOSS_GORGON_DRAGON);
    } else {
        dungeon_boss.active = 0;
        enemies_spawn_room(current_floor, room_id);
        if (current_floor == 0) music_play(MUSIC_FLOOR1_CRYPT);
        else if (current_floor == 1) music_play(MUSIC_FLOOR2_MAGMA);
        else music_play(MUSIC_FLOOR3_DRAGON);
    }

    dungeon_render_hud();
    dungeon_render_room();
}

static void vram_print(unsigned int adr, const char *str) {
    vram_adr(adr);
    while (*str) {
        vram_put(*str++);
    }
}

void dungeon_render_hud(void) {
    unsigned char i;

    // Row 0: Top Border
    vram_adr(NTADR_A(0, 0));
    vram_put(0x80);
    for (i = 1; i < 31; i++) vram_put(0x81);
    vram_put(0x82);

    // Row 1: Labels
    vram_adr(NTADR_A(0, 1));
    vram_put(0x83);
    for (i = 1; i < 31; i++) vram_put(' ');
    vram_put(0x84);

    // Row 2: Status Numbers
    vram_adr(NTADR_A(0, 2));
    vram_put(0x83);
    for (i = 1; i < 31; i++) vram_put(' ');
    vram_put(0x84);

    // Row 3: Bottom Border
    vram_adr(NTADR_A(0, 3));
    vram_put(0x85);
    for (i = 1; i < 31; i++) vram_put(0x86);
    vram_put(0x87);

    // Labels
    vram_print(NTADR_A(2, 1), "LIFE");
    vram_print(NTADR_A(12, 1), "KEY");
    vram_print(NTADR_A(18, 1), "GOLD");
    vram_print(NTADR_A(26, 1), "FLR");

    dungeon_update_hud_stats();
}

void dungeon_update_hud_stats(void) {
    unsigned char i;
    unsigned int g = hero.gold;
    unsigned char d1, d2, d3, d4;

    // Hearts (Up to 4 hearts / 8 HP displayed!)
    vram_adr(NTADR_A(2, 2));
    for (i = 0; i < (hero.max_hp / 2); i++) {
        if ((i * 2 + 2) <= hero.hp) {
            vram_put(0x24); // Full Heart
        } else if ((i * 2 + 1) <= hero.hp) {
            vram_put(0x24);
        } else {
            vram_put(0x25); // Empty Heart
        }
    }
    vram_put(' ');

    // Keys
    vram_adr(NTADR_A(12, 2));
    vram_put(0x26);
    vram_put('0' + (hero.keys % 10));

    // Gold
    d4 = g % 10; g /= 10;
    d3 = g % 10; g /= 10;
    d2 = g % 10; g /= 10;
    d1 = g % 10;
    vram_adr(NTADR_A(18, 2));
    vram_put(0x27);
    vram_put('0' + d1);
    vram_put('0' + d2);
    vram_put('0' + d3);
    vram_put('0' + d4);

    // Floor & Room
    vram_adr(NTADR_A(26, 2));
    vram_put('F');
    vram_put('1' + current_floor);
    vram_put('-');
    vram_put('1' + current_room_id);
}

void dungeon_render_room(void) {
    unsigned char r, c;
    unsigned char tile_type;
    const unsigned char *gfx;
    unsigned int base_adr;

    for (r = 0; r < ROOM_ROWS; r++) {
        // Top half of 16x16 metatiles
        base_adr = NTADR_A(0, 4 + (r * 2));
        vram_adr(base_adr);
        for (c = 0; c < ROOM_COLS; c++) {
            tile_type = room_tiles[r][c];
            if (tile_type > 11) tile_type = 0;
            gfx = METATILE_GFX[tile_type];
            vram_put(gfx[0]);
            vram_put(gfx[1]);
        }

        // Bottom half of 16x16 metatiles
        base_adr = NTADR_A(0, 5 + (r * 2));
        vram_adr(base_adr);
        for (c = 0; c < ROOM_COLS; c++) {
            tile_type = room_tiles[r][c];
            if (tile_type > 11) tile_type = 0;
            gfx = METATILE_GFX[tile_type];
            vram_put(gfx[2]);
            vram_put(gfx[3]);
        }
    }
}

void dungeon_update_tiles(void) {
    // Spikes timer
    spike_timer++;
    if (spike_timer >= 60) {
        spike_timer = 0;
        spike_state ^= 1;
    }
}

unsigned char dungeon_get_tile_at_pixel(unsigned char px, unsigned char py) {
    unsigned char col = px >> 4;
    unsigned char row;
    if (py < 32 || py >= 224) return TILE_WALL;
    row = (py - 32) >> 4;
    if (col >= ROOM_COLS || row >= ROOM_ROWS) return TILE_WALL;
    return room_tiles[row][col];
}

void dungeon_break_pot(unsigned char col, unsigned char row) {
    if (col >= ROOM_COLS || row >= ROOM_ROWS) return;
    if (room_tiles[row][col] == TILE_POT) {
        room_tiles[row][col] = TILE_FLOOR;
        sfx_play(SFX_ENEMY_HIT, 1);
        item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, ((col + row) & 1) ? DROP_HEART : DROP_COIN);
        dungeon_render_room();
    }
}

void dungeon_open_chest(unsigned char col, unsigned char row) {
    if (col >= ROOM_COLS || row >= ROOM_ROWS) return;
    if (room_tiles[row][col] == TILE_CHEST_CLOSED) {
        room_tiles[row][col] = TILE_CHEST_OPEN;
        sfx_play(SFX_KEY_CHEST, 0);

        // Chest contents based on floor and room!
        if (current_floor == 0) {
            if (current_room_id == 1) item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_KEY);
            else if (current_room_id == 2) item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_SWORD_SILVER);
            else if (current_room_id == 3) item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_POTION);
            else item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_TOKEN_VALOR);
        } else if (current_floor == 1) {
            if (current_room_id == 1) item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_ARMOR_PALADIN);
            else if (current_room_id == 2) item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_BOOTS);
            else item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_GEM);
        } else {
            if (current_room_id == 1) item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_SWORD_EXCALIBUR);
            else if (current_room_id == 2) item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_ARMOR_DRAGON);
            else item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_POTION);
        }

        dungeon_render_room();
    }
}

void dungeon_unlock_door(unsigned char col, unsigned char row) {
    if (col >= ROOM_COLS || row >= ROOM_ROWS) return;
    if (room_tiles[row][col] == TILE_DOOR_LOCKED) {
        if (hero.keys > 0) {
            hero.keys--;
            room_tiles[row][col] = TILE_DOOR_OPEN;
            // Also open adjacent door tile
            if (col > 0 && room_tiles[row][col-1] == TILE_DOOR_LOCKED) room_tiles[row][col-1] = TILE_DOOR_OPEN;
            if (col < ROOM_COLS-1 && room_tiles[row][col+1] == TILE_DOOR_LOCKED) room_tiles[row][col+1] = TILE_DOOR_OPEN;
            sfx_play(SFX_DOOR_UNLOCK, 0);
            dungeon_render_hud();
            dungeon_render_room();
        }
    }
}
