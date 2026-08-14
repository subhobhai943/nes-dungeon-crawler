#ifndef _ENEMIES_H_
#define _ENEMIES_H_

#define MAX_ENEMIES 6
#define MAX_PROJECTILES 6
#define MAX_DROPS 4

// Enemy Types
#define ENEMY_NONE         0
#define ENEMY_SLIME        1
#define ENEMY_SKELETON     2
#define ENEMY_KNIGHT       3
#define ENEMY_BAT          4
#define ENEMY_FIRE_DEMON   5
#define ENEMY_GHOUL        6

// Boss Types
#define BOSS_NONE          0
#define BOSS_SKELETON_KING 1
#define BOSS_MAGMA_GOLEM   2
#define BOSS_GORGON_DRAGON 3

// Item Drop Types
#define DROP_NONE            0
#define DROP_HEART           1
#define DROP_KEY             2
#define DROP_GEM             3
#define DROP_COIN            4
#define DROP_POTION          5
#define DROP_SWORD_SILVER    6
#define DROP_ARMOR_PALADIN   7
#define DROP_BOOTS           8
#define DROP_TOKEN_VALOR     9
#define DROP_SWORD_EXCALIBUR 10
#define DROP_ARMOR_DRAGON    11

typedef struct {
    unsigned char type;
    unsigned char active;
    unsigned char x;
    unsigned char y;
    unsigned char dir;
    unsigned char hp;
    unsigned char max_hp;
    unsigned char anim_frame;
    unsigned char timer;
    unsigned char hurt_timer;
    signed char   vx;
    signed char   vy;
    unsigned char attack_cooldown;
} Enemy;

typedef struct {
    unsigned char active;
    unsigned char x;
    unsigned char y;
    signed char   vx;
    signed char   vy;
    unsigned char timer;
    unsigned char is_boulder;
} Projectile;

typedef struct {
    unsigned char type;
    unsigned char active;
    unsigned char x;
    unsigned char y;
    unsigned char timer;
} ItemDrop;

typedef struct {
    unsigned char active;
    unsigned char type;         // BOSS_SKELETON_KING, BOSS_MAGMA_GOLEM, BOSS_GORGON_DRAGON
    unsigned char x;
    unsigned char y;
    unsigned char hp;
    unsigned char max_hp;
    unsigned char phase;        // 1, 2, 3
    unsigned char timer;
    unsigned char attack_timer;
    unsigned char anim_frame;
    unsigned char hurt_timer;
    signed char   vx;
    signed char   vy;
} Boss;

extern Enemy enemies[MAX_ENEMIES];
extern Projectile projectiles[MAX_PROJECTILES];
extern ItemDrop item_drops[MAX_DROPS];
extern Boss dungeon_boss;

void enemies_init(void);
void enemies_clear(void);
void enemies_spawn_room(unsigned char floor_id, unsigned char room_id);
void enemies_update(void);
void enemies_render(void);

void projectile_spawn(unsigned char x, unsigned char y, signed char vx, signed char vy, unsigned char is_boulder);
void projectiles_update(void);
void projectiles_render(void);

void item_drop_spawn(unsigned char x, unsigned char y, unsigned char type);
void item_drops_update(void);
void item_drops_render(void);

void boss_spawn(unsigned char boss_type);
void boss_update(void);
void boss_render(void);
void boss_take_damage(unsigned char dmg);

#endif // _ENEMIES_H_
