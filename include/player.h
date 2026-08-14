#ifndef _PLAYER_H_
#define _PLAYER_H_

// Player directions
#define DIR_DOWN  0
#define DIR_UP    1
#define DIR_LEFT  2
#define DIR_RIGHT 3

typedef struct {
    unsigned char x;
    unsigned char y;
    unsigned char dir;
    unsigned char anim_frame;
    unsigned char anim_timer;
    unsigned char is_moving;
    unsigned char is_attacking;
    unsigned char attack_timer;
    unsigned char hp;           // Max 6 (3 hearts, each heart = 2 HP)
    unsigned char max_hp;
    unsigned char keys;
    unsigned int  gold;
    unsigned char invulnerable; // Invincibility flash frame counter
    signed char   knockback_x;
    signed char   knockback_y;
    unsigned char potions;
    unsigned char has_boss_key;
} Player;

extern Player hero;

void player_init(void);
void player_update(void);
void player_render(void);
void player_take_damage(unsigned char dmg, unsigned char source_x, unsigned char source_y);
void player_heal(unsigned char amount);
void player_add_gold(unsigned int amount);
void player_add_key(void);
void player_use_potion(void);

#endif // _PLAYER_H_
