#ifndef _DUNGEON_H_
#define _DUNGEON_H_

#define ROOM_COLS 16
#define ROOM_ROWS 12
#define ROOMS_PER_FLOOR 6
#define TOTAL_FLOORS 3

// Metatile types
#define TILE_FLOOR         0
#define TILE_WALL          1
#define TILE_WATER_LAVA    2
#define TILE_DOOR_LOCKED   3
#define TILE_DOOR_OPEN     4
#define TILE_CHEST_CLOSED  5
#define TILE_CHEST_OPEN    6
#define TILE_POT           7
#define TILE_SPIKES        8
#define TILE_STAIRS        9
#define TILE_TORCH         10
#define TILE_ALTAR         11

typedef struct {
    unsigned char id;
    unsigned char doors[4];         // North, South, West, East (0=Wall, 1=Open, 2=Locked, 3=BossDoor, 255=None)
    unsigned char target_room[4];   // Connected room index for each direction
    unsigned char tiles[ROOM_ROWS][ROOM_COLS];
    unsigned char enemy_count;
    unsigned char enemy_types[4];
    unsigned char enemy_x[4];
    unsigned char enemy_y[4];
} DungeonRoomDef;

extern unsigned char current_floor;
extern unsigned char current_room_id;
extern unsigned char room_tiles[ROOM_ROWS][ROOM_COLS];
extern unsigned char spike_state;

void dungeon_init(void);
void dungeon_load_floor(unsigned char floor_id);
void dungeon_load_room(unsigned char room_id);
void dungeon_render_room(void);
void dungeon_render_hud(void);
void dungeon_update_hud_stats(void);
void dungeon_update_tiles(void);
unsigned char dungeon_get_tile_at_pixel(unsigned char px, unsigned char py);
void dungeon_break_pot(unsigned char col, unsigned char row);
void dungeon_open_chest(unsigned char col, unsigned char row);
void dungeon_unlock_door(unsigned char col, unsigned char row);
const char* dungeon_get_floor_name(unsigned char floor_id);

#endif // _DUNGEON_H_
