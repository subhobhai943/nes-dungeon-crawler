#include "../include/neslib.h"
#include "../include/dungeon.h"
#include "../include/player.h"
#include "../include/enemies.h"
#include "../include/audio.h"

unsigned char current_room_id = 0;
unsigned char room_tiles[ROOM_ROWS][ROOM_COLS];
unsigned char spike_state = 0;
static unsigned char spike_timer = 0;
static unsigned char torch_frame = 0;
static unsigned char torch_timer = 0;

// Metatile to 4x (8x8) Tile ID Mapping: [TL, TR, BL, BR]
static const unsigned char METATILE_GFX[11][4] = {
    { 0x88, 0x88, 0x88, 0x88 }, // 0: FLOOR
    { 0x90, 0x90, 0x90, 0x90 }, // 1: WALL
    { 0xAA, 0xAB, 0xAB, 0xAA }, // 2: WATER
    { 0x98, 0x99, 0x9A, 0x9B }, // 3: DOOR_LOCKED
    { 0x9C, 0x9D, 0x9E, 0x9F }, // 4: DOOR_OPEN
    { 0x88, 0x88, 0xA0, 0xA1 }, // 5: CHEST_CLOSED
    { 0x88, 0x88, 0xA2, 0xA3 }, // 6: CHEST_OPEN
    { 0x88, 0x88, 0xA4, 0x88 }, // 7: POT
    { 0xA6, 0xA6, 0xA6, 0xA6 }, // 8: SPIKES_RETRACTED
    { 0xA8, 0xA9, 0xA8, 0xA9 }, // 9: STAIRS
    { 0x93, 0x90, 0x90, 0x90 }  // 10: TORCH
};

// 8 Distinct Dungeon Room Blueprints
static const DungeonRoom ROOMS[TOTAL_ROOMS] = {
    // Room 0: Entrance Chamber
    {
        0,
        { 0, 1, 0, 1 },         // North:None, South:Open(R2), West:None, East:Open(R1)
        { 255, 2, 255, 1 },
        {
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
            {1,0,0,0,0,7,0,0,0,0,7,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,7,0,0,0,0,0,0,0,0,7,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
            {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1},
            {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1}
        },
        2, { ENEMY_SLIME, ENEMY_SLIME, 0, 0 }, { 64, 180, 0, 0 }, { 96, 120, 0, 0 },
        0, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, 0
    },

    // Room 1: Ancient Armory (Key Room)
    {
        1,
        { 1, 0, 1, 0 },         // North:Open(R3), South:None, West:Open(R0), East:None
        { 3, 255, 0, 255 },
        {
            {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1},
            {1,10,0,0,0,0,0,4,4,0,0,0,0,0,10,1},
            {1,0,1,1,0,0,0,0,0,0,0,1,1,0,0,1},
            {1,0,1,1,0,0,5,0,0,0,0,1,1,0,0,1},
            {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,7,0,0,0,0,0,0,0,0,0,0,7,0,1},
            {1,0,7,0,0,1,1,1,1,1,0,0,0,7,0,1},
            {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
        },
        2, { ENEMY_SKELETON, ENEMY_SKELETON, 0, 0 }, { 160, 80, 0, 0 }, { 80, 140, 0, 0 },
        0, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, 0
    },

    // Room 2: Trap Gauntlet
    {
        2,
        { 1, 0, 0, 1 },         // North:Open(R0), South:None, West:None, East:Open(R4)
        { 0, 255, 255, 4 },
        {
            {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1},
            {1,10,0,0,0,0,0,4,4,0,0,0,0,0,10,1},
            {1,0,8,8,0,0,0,0,0,0,0,8,8,0,0,1},
            {1,0,8,8,0,7,0,0,0,7,0,8,8,0,0,1},
            {1,0,0,0,0,0,8,8,8,0,0,0,0,0,0,4},
            {1,0,0,0,0,0,8,8,8,0,0,0,0,0,0,4},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,7,0,0,8,8,8,8,8,0,0,0,7,0,1},
            {1,0,7,0,0,0,0,0,0,0,0,0,0,7,0,1},
            {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
        },
        2, { ENEMY_SLIME, ENEMY_SKELETON, 0, 0 }, { 100, 170, 0, 0 }, { 100, 90, 0, 0 },
        0, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, 0
    },

    // Room 3: Crypt of Shadows
    {
        3,
        { 0, 1, 1, 0 },         // North:None, South:Open(R1), West:Locked(R5), East:None
        { 255, 1, 5, 255 },
        {
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
            {1,0,0,1,1,0,0,0,0,0,0,1,1,0,0,1},
            {1,0,0,1,1,0,0,0,0,0,0,1,1,0,0,1},
            {3,0,0,0,0,0,0,5,0,0,0,0,0,0,0,1},
            {3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,7,0,0,1,1,1,1,1,0,0,0,7,0,1},
            {1,0,7,0,0,0,0,0,0,0,0,0,0,7,0,1},
            {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
            {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1},
            {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1}
        },
        2, { ENEMY_KNIGHT, ENEMY_SKELETON, 0, 0 }, { 120, 180, 0, 0 }, { 80, 140, 0, 0 },
        0, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, 0
    },

    // Room 4: Sunken Catacombs
    {
        4,
        { 1, 0, 1, 0 },         // North:Open(R5), South:None, West:Open(R2), East:None
        { 5, 255, 2, 255 },
        {
            {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1},
            {1,10,0,0,2,2,0,4,4,0,2,2,0,0,10,1},
            {1,0,0,0,2,2,0,0,0,0,2,2,0,0,0,1},
            {1,0,0,0,2,2,0,0,0,0,2,2,0,5,0,1},
            {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {4,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,2,2,0,0,0,0,2,2,0,0,0,1},
            {1,0,0,0,2,2,0,0,0,0,2,2,0,0,0,1},
            {1,0,7,0,2,2,0,0,0,0,2,2,0,7,0,1},
            {1,10,0,0,2,2,0,0,0,0,2,2,0,0,10,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
        },
        3, { ENEMY_SLIME, ENEMY_SLIME, ENEMY_SKELETON, 0 }, { 70, 160, 120, 0 }, { 70, 70, 140, 0 },
        0, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, 0
    },

    // Room 5: Royal Treasure Vault
    {
        5,
        { 0, 1, 3, 1 },         // North:None, South:Open(R4), West:Locked(R6), East:Open(R3)
        { 255, 4, 6, 3 },
        {
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,10,5,0,0,0,0,5,0,0,0,0,0,5,10,1},
            {1,0,0,0,1,1,0,0,0,1,1,0,0,0,0,1},
            {1,0,0,0,1,1,0,0,0,1,1,0,0,0,0,1},
            {3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
            {3,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,7,0,0,8,8,8,8,8,0,0,0,7,0,1},
            {1,0,7,0,0,0,0,0,0,0,0,0,0,7,0,1},
            {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
            {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1},
            {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1}
        },
        2, { ENEMY_KNIGHT, ENEMY_KNIGHT, 0, 0 }, { 80, 160, 0, 0 }, { 90, 90, 0, 0 },
        0, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, 0
    },

    // Room 6: Dragon's Antechamber
    {
        6,
        { 3, 0, 0, 1 },         // North:Locked(R7 Boss), South:None, West:None, East:Open(R5)
        { 7, 255, 255, 5 },
        {
            {1,1,1,1,1,1,1,3,3,1,1,1,1,1,1,1},
            {1,10,0,0,0,0,0,3,3,0,0,0,0,0,10,1},
            {1,0,7,7,0,0,0,0,0,0,0,7,7,0,0,1},
            {1,0,7,7,0,0,0,0,0,0,0,7,7,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,4},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,1,1,0,0,0,1,1,0,0,0,0,1},
            {1,0,0,0,1,1,0,0,0,1,1,0,0,0,0,1},
            {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1}
        },
        2, { ENEMY_KNIGHT, ENEMY_SKELETON, 0, 0 }, { 100, 150, 0, 0 }, { 120, 120, 0, 0 },
        0, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, 0
    },

    // Room 7: Lair of the Gorgon Dragon (Boss Room)
    {
        7,
        { 0, 1, 0, 0 },         // North:None, South:Open(R6), West:None, East:None
        { 255, 6, 255, 255 },
        {
            {1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1},
            {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1},
            {1,0,7,0,0,0,0,0,0,0,0,0,0,7,0,1},
            {1,10,0,0,0,0,0,0,0,0,0,0,0,0,10,1},
            {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1},
            {1,1,1,1,1,1,1,4,4,1,1,1,1,1,1,1}
        },
        0, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 },
        0, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, 0
    }
};

void dungeon_init(void) {
    current_room_id = 0;
    spike_state = 0;
    spike_timer = 0;
    torch_frame = 0;
    torch_timer = 0;
    dungeon_load_room(0);
}

void dungeon_load_room(unsigned char room_id) {
    unsigned char r, c;
    if (room_id >= TOTAL_ROOMS) room_id = 0;
    current_room_id = room_id;

    for (r = 0; r < ROOM_ROWS; r++) {
        for (c = 0; c < ROOM_COLS; c++) {
            room_tiles[r][c] = ROOMS[room_id].tiles[r][c];
        }
    }

    enemies_clear();

    if (room_id == 7) {
        // Boss Room
        boss_init();
        music_play(MUSIC_BOSS);
    } else {
        dungeon_boss.active = 0;
        enemies_spawn_room(room_id);
        music_play(MUSIC_DUNGEON);
    }
}

// Writes a string at given nametable address
static void vram_print(unsigned int adr, const char *str) {
    vram_adr(adr);
    while (*str) {
        vram_put(*str);
        str++;
    }
}

void dungeon_render_hud(void) {
    unsigned char i;
    // Top border
    vram_adr(NTADR_A(0, 0));
    vram_put(0x80);
    for (i = 1; i < 31; i++) vram_put(0x81);
    vram_put(0x82);

    // Row 1: Status items
    vram_adr(NTADR_A(0, 1));
    vram_put(0x83);
    for (i = 1; i < 31; i++) vram_put(0x00);
    vram_put(0x84);

    // Row 2: Status text
    vram_adr(NTADR_A(0, 2));
    vram_put(0x83);
    for (i = 1; i < 31; i++) vram_put(0x00);
    vram_put(0x84);

    // Bottom border of HUD
    vram_adr(NTADR_A(0, 3));
    vram_put(0x85);
    for (i = 1; i < 31; i++) vram_put(0x86);
    vram_put(0x87);

    // Labels
    vram_print(NTADR_A(2, 1), "LIFE");
    vram_print(NTADR_A(12, 1), "KEY");
    vram_print(NTADR_A(19, 1), "GOLD");
    vram_print(NTADR_A(27, 1), "RM");

    dungeon_update_hud_stats();
}

void dungeon_update_hud_stats(void) {
    unsigned char i;
    unsigned int gold_val = hero.gold;
    unsigned char d1, d2, d3, d4;

    // Render Hearts (Max 3 hearts displayed, '$' is full heart, '%' is empty heart)
    vram_adr(NTADR_A(2, 2));
    for (i = 0; i < 3; i++) {
        if ((i * 2 + 2) <= hero.hp) {
            vram_put(0x24); // Full Heart
        } else if ((i * 2 + 1) <= hero.hp) {
            vram_put(0x24); // Half / Full Heart
        } else {
            vram_put(0x25); // Empty Heart
        }
    }
    vram_put(' ');

    // Render Keys icon + count
    vram_adr(NTADR_A(12, 2));
    vram_put(0x26); // Key icon
    vram_put('0' + (hero.keys % 10));

    // Render Gold icon + 4-digit score
    d4 = gold_val % 10; gold_val /= 10;
    d3 = gold_val % 10; gold_val /= 10;
    d2 = gold_val % 10; gold_val /= 10;
    d1 = gold_val % 10;

    vram_adr(NTADR_A(19, 2));
    vram_put(0x27); // Coin icon
    vram_put('0' + d1);
    vram_put('0' + d2);
    vram_put('0' + d3);
    vram_put('0' + d4);

    // Render Room ID
    vram_adr(NTADR_A(27, 2));
    vram_put('B');
    vram_put('1' + current_room_id);
}

void dungeon_render_room(void) {
    unsigned char r, c;
    unsigned char tile_type;
    const unsigned char *gfx;
    unsigned int base_adr;

    // Playfield spans Rows 4 to 27 (12 metatile rows = 24 tile rows)
    // Columns 0 to 31 (16 metatile cols = 32 tile cols)
    for (r = 0; r < ROOM_ROWS; r++) {
        // Top sub-row of 8x8 tiles
        base_adr = NTADR_A(0, 4 + (r * 2));
        vram_adr(base_adr);
        for (c = 0; c < ROOM_COLS; c++) {
            tile_type = room_tiles[r][c];
            if (tile_type > 10) tile_type = 0;
            gfx = METATILE_GFX[tile_type];
            vram_put(gfx[0]);
            vram_put(gfx[1]);
        }

        // Bottom sub-row of 8x8 tiles
        base_adr = NTADR_A(0, 5 + (r * 2));
        vram_adr(base_adr);
        for (c = 0; c < ROOM_COLS; c++) {
            tile_type = room_tiles[r][c];
            if (tile_type > 10) tile_type = 0;
            gfx = METATILE_GFX[tile_type];
            vram_put(gfx[2]);
            vram_put(gfx[3]);
        }
    }
}

unsigned char dungeon_get_tile_at_pixel(unsigned char px, unsigned char py) {
    unsigned char col, row;
    if (py < 32 || py >= 224) return TILE_WALL;
    col = px >> 4; // divide by 16
    row = (py - 32) >> 4;
    if (col >= ROOM_COLS || row >= ROOM_ROWS) return TILE_WALL;
    return room_tiles[row][col];
}

void dungeon_break_pot(unsigned char col, unsigned char row) {
    if (col >= ROOM_COLS || row >= ROOM_ROWS) return;
    if (room_tiles[row][col] == TILE_POT) {
        room_tiles[row][col] = TILE_FLOOR;
        sfx_play(SFX_ENEMY_HIT, 3);
        
        // 50% chance drop heart, 50% drop coin
        if ((col + row) & 1) {
            item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_HEART);
        } else {
            item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_COIN);
        }
    }
}

void dungeon_open_chest(unsigned char col, unsigned char row) {
    if (col >= ROOM_COLS || row >= ROOM_ROWS) return;
    if (room_tiles[row][col] == TILE_CHEST_CLOSED) {
        room_tiles[row][col] = TILE_CHEST_OPEN;
        sfx_play(SFX_KEY_CHEST, 0);

        // Room specific treasure!
        if (current_room_id == 1) {
            item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_KEY);
        } else if (current_room_id == 3) {
            item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_POTION);
        } else if (current_room_id == 4) {
            item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_GEM);
        } else if (current_room_id == 5) {
            if (col < 8) {
                item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_KEY);
            } else {
                item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_GEM);
            }
        } else {
            item_drop_spawn((col << 4) + 4, 32 + (row << 4) + 4, DROP_COIN);
        }
    }
}

void dungeon_unlock_door(unsigned char col, unsigned char row) {
    if (col >= ROOM_COLS || row >= ROOM_ROWS) return;
    if (room_tiles[row][col] == TILE_DOOR_LOCKED) {
        if (hero.keys > 0) {
            hero.keys--;
            room_tiles[row][col] = TILE_DOOR_OPEN;
            // Also open paired door tile if 2-wide
            if (col > 0 && room_tiles[row][col - 1] == TILE_DOOR_LOCKED) room_tiles[row][col - 1] = TILE_DOOR_OPEN;
            if (col < (ROOM_COLS - 1) && room_tiles[row][col + 1] == TILE_DOOR_LOCKED) room_tiles[row][col + 1] = TILE_DOOR_OPEN;
            if (row > 0 && room_tiles[row - 1][col] == TILE_DOOR_LOCKED) room_tiles[row - 1][col] = TILE_DOOR_OPEN;
            if (row < (ROOM_ROWS - 1) && room_tiles[row + 1][col] == TILE_DOOR_LOCKED) room_tiles[row + 1][col] = TILE_DOOR_OPEN;
            sfx_play(SFX_DOOR_UNLOCK, 0);
        }
    }
}

void dungeon_update_tiles(void) {
    // Spikes alternate every 60 frames (1 second)
    spike_timer++;
    if (spike_timer >= 60) {
        spike_timer = 0;
        spike_state ^= 1;
    }

    // Torch flicker
    torch_timer++;
    if (torch_timer >= 15) {
        torch_timer = 0;
        torch_frame ^= 1;
    }
}
