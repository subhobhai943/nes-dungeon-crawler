#ifndef _PLAYER_H_
#define _PLAYER_H_

// Player directions
#define DIR_DOWN  0
#define DIR_UP    1
#define DIR_LEFT  2
#define DIR_RIGHT 3

// Weapon Tiers
#define WEAPON_IRON_SWORD       0
#define WEAPON_SILVER_BLADE     1
#define WEAPON_FLAME_EXCALIBUR  2

// Armor / Outfit Tiers
#define ARMOR_RECRUIT_TUNIC     0
#define ARMOR_PALADIN_STEEL     1
#define ARMOR_DRAGON_GOLD       2

typedef struct {
    unsigned char x;
    unsigned char y;
    unsigned char dir;
    unsigned char anim_frame;
    unsigned char anim_timer;
    unsigned char is_moving;
    unsigned char is_attacking;
    unsigned char attack_timer;
    unsigned char hp;           // 2 HP per heart
    unsigned char max_hp;       // 6 = 3 hearts, 8 = 4 hearts
    unsigned char keys;
    unsigned int  gold;
    unsigned char invulnerable; // Damage flash timer
    signed char   knockback_x;
    signed char   knockback_y;
    unsigned char potions;
    
    // Equipment & Outfits
    unsigned char weapon_tier;
    unsigned char armor_tier;
    unsigned char has_swift_boots;
    unsigned char has_valor_token;
    unsigned char has_shield_token;

    // Sword Beam Projectile
    unsigned char beam_active;
    unsigned char beam_x;
    unsigned char beam_y;
    unsigned char beam_dir;
    unsigned char beam_timer;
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
void player_equip_weapon(unsigned char tier);
void player_equip_armor(unsigned char tier);
void player_update_palette(void);

#endif // _PLAYER_H_
