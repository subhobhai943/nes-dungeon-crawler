#include "../include/neslib.h"
#include "../include/player.h"
#include "../include/dungeon.h"
#include "../include/enemies.h"
#include "../include/audio.h"

Player hero;

// Metasprites: Facing DOWN
static const unsigned char HERO_DOWN_STAND[] = {
    0, 0, 0x00, 0,
    8, 0, 0x01, 0,
    0, 8, 0x02, 0,
    8, 8, 0x03, 0,
    0, 0x80
};

static const unsigned char HERO_DOWN_WALK[] = {
    0, 0, 0x04, 0,
    8, 0, 0x05, 0,
    0, 8, 0x06, 0,
    8, 8, 0x07, 0,
    0, 0x80
};

// Facing UP
static const unsigned char HERO_UP_STAND[] = {
    0, 0, 0x08, 0,
    8, 0, 0x09, 0,
    0, 8, 0x0A, 0,
    8, 8, 0x0B, 0,
    0, 0x80
};

// Facing RIGHT
static const unsigned char HERO_RIGHT_STAND[] = {
    0, 0, 0x0C, 0,
    8, 0, 0x0D, 0,
    0, 8, 0x0E, 0,
    8, 8, 0x0F, 0,
    0, 0x80
};

// Facing LEFT
static const unsigned char HERO_LEFT_STAND[] = {
    0, 0, 0x0D, OAM_FLIP_H,
    8, 0, 0x0C, OAM_FLIP_H,
    0, 8, 0x0F, OAM_FLIP_H,
    8, 8, 0x0E, OAM_FLIP_H,
    0, 0x80
};

void player_init(void) {
    hero.x = 120;
    hero.y = 130;
    hero.dir = DIR_DOWN;
    hero.anim_frame = 0;
    hero.anim_timer = 0;
    hero.is_moving = 0;
    hero.is_attacking = 0;
    hero.attack_timer = 0;
    hero.hp = 6;
    hero.max_hp = 6;
    hero.keys = 0;
    hero.gold = 0;
    hero.invulnerable = 0;
    hero.knockback_x = 0;
    hero.knockback_y = 0;
    hero.potions = 1;

    hero.weapon_tier = WEAPON_IRON_SWORD;
    hero.armor_tier = ARMOR_RECRUIT_TUNIC;
    hero.has_swift_boots = 0;
    hero.has_valor_token = 0;
    hero.has_shield_token = 0;

    hero.beam_active = 0;
    hero.beam_timer = 0;
    
    player_update_palette();
}

void player_update_palette(void) {
    // Dynamic outfit color palette swapping for Sprite 0
    if (hero.armor_tier == ARMOR_DRAGON_GOLD) {
        // Radiant Gold & White
        pal_col(16 + 1, 0x17); // Gold / Brown
        pal_col(16 + 2, 0x27); // Bright Gold
        pal_col(16 + 3, 0x30); // White
    } else if (hero.armor_tier == ARMOR_PALADIN_STEEL) {
        // Paladin Royal Blue & Silver
        pal_col(16 + 1, 0x12); // Deep Blue
        pal_col(16 + 2, 0x21); // Sky Blue
        pal_col(16 + 3, 0x30); // White Steel
    } else {
        // Recruit Crimson Knight
        pal_col(16 + 1, 0x16); // Red
        pal_col(16 + 2, 0x28); // Gold/Skin
        pal_col(16 + 3, 0x30); // White Steel
    }
}

static unsigned char is_walkable(unsigned char px, unsigned char py) {
    unsigned char tile = dungeon_get_tile_at_pixel(px, py);
    if (tile == TILE_FLOOR || tile == TILE_DOOR_OPEN || tile == TILE_SPIKES || tile == TILE_STAIRS || tile == TILE_CHEST_OPEN) {
        return 1;
    }
    if (tile == TILE_DOOR_LOCKED) {
        dungeon_unlock_door(px >> 4, (py - 32) >> 4);
    }
    return 0;
}

static unsigned char can_move_to(unsigned char new_x, unsigned char new_y) {
    if (!is_walkable(new_x + 2, new_y + 4)) return 0;
    if (!is_walkable(new_x + 13, new_y + 4)) return 0;
    if (!is_walkable(new_x + 2, new_y + 15)) return 0;
    if (!is_walkable(new_x + 13, new_y + 15)) return 0;
    return 1;
}

static void spawn_sword_beam(void) {
    if (hero.beam_active) return;
    hero.beam_active = 1;
    hero.beam_dir = hero.dir;
    hero.beam_x = hero.x + 4;
    hero.beam_y = hero.y + 4;
    hero.beam_timer = 50;
    sfx_play(SFX_COIN, 1);
}

static void check_sword_hit(void) {
    unsigned char hx = hero.x;
    unsigned char hy = hero.y;
    unsigned char hw = 16, hh = 16;
    unsigned char dmg = 1 + hero.weapon_tier;
    unsigned char i;

    if (hero.dir == DIR_DOWN) {
        hy += 12; hh = 16;
    } else if (hero.dir == DIR_UP) {
        hy = (hy > 12) ? hy - 12 : 0; hh = 16;
    } else if (hero.dir == DIR_LEFT) {
        hx = (hx > 12) ? hx - 12 : 0; hw = 16;
    } else if (hero.dir == DIR_RIGHT) {
        hx += 12; hw = 16;
    }

    // Pots & chests
    {
        unsigned char check_px = hx + 8;
        unsigned char check_py = hy + 8;
        unsigned char col = check_px >> 4;
        unsigned char row = (check_py >= 32) ? ((check_py - 32) >> 4) : 0;
        dungeon_break_pot(col, row);
        dungeon_open_chest(col, row);
    }

    // Enemies
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active || enemies[i].hurt_timer > 0) continue;
        if (hx + hw >= enemies[i].x && hx <= enemies[i].x + 14 &&
            hy + hh >= enemies[i].y && hy <= enemies[i].y + 14) {
            
            if (enemies[i].hp <= dmg) {
                enemies[i].hp = 0;
                enemies[i].active = 0;
                sfx_play(SFX_ENEMY_HIT, 3);
                // Drop coin or heart
                item_drop_spawn(enemies[i].x + 2, enemies[i].y + 2, ((i + hero.x) & 1) ? DROP_COIN : DROP_HEART);
                player_add_gold(25 * (current_floor + 1));
            } else {
                enemies[i].hp -= dmg;
                enemies[i].hurt_timer = 15;
                sfx_play(SFX_ENEMY_HIT, 3);
            }
        }
    }

    // Boss
    if (dungeon_boss.active && dungeon_boss.hurt_timer == 0) {
        unsigned char bw = (dungeon_boss.type == BOSS_SKELETON_KING) ? 16 : 30;
        unsigned char bh = (dungeon_boss.type == BOSS_SKELETON_KING) ? 16 : 30;
        if (hx + hw >= dungeon_boss.x && hx <= dungeon_boss.x + bw &&
            hy + hh >= dungeon_boss.y && hy <= dungeon_boss.y + bh) {
            boss_take_damage(dmg);
        }
    }
}

void player_update(void) {
    unsigned char pad = pad_state(0);
    unsigned char pad_new = pad_trigger(0);
    unsigned char new_x = hero.x;
    unsigned char new_y = hero.y;
    unsigned char speed = hero.has_swift_boots ? 2 : 1;
    unsigned char i;

    // Knockback
    if (hero.knockback_x != 0 || hero.knockback_y != 0) {
        if (can_move_to(hero.x + hero.knockback_x, hero.y + hero.knockback_y)) {
            hero.x += hero.knockback_x;
            hero.y += hero.knockback_y;
        }
        hero.knockback_x = 0;
        hero.knockback_y = 0;
    }

    if (hero.invulnerable > 0) {
        hero.invulnerable--;
    }

    // Sword Beam Movement
    if (hero.beam_active) {
        if (hero.beam_dir == DIR_DOWN) hero.beam_y += 3;
        else if (hero.beam_dir == DIR_UP) hero.beam_y = (hero.beam_y > 3) ? hero.beam_y - 3 : 0;
        else if (hero.beam_dir == DIR_LEFT) hero.beam_x = (hero.beam_x > 3) ? hero.beam_x - 3 : 0;
        else if (hero.beam_dir == DIR_RIGHT) hero.beam_x += 3;

        hero.beam_timer--;
        if (hero.beam_timer == 0 || hero.beam_x < 8 || hero.beam_x > 240 || hero.beam_y < 36 || hero.beam_y > 216) {
            hero.beam_active = 0;
        } else {
            // Beam hits enemies
            for (i = 0; i < MAX_ENEMIES; i++) {
                if (!enemies[i].active || enemies[i].hurt_timer > 0) continue;
                if (hero.beam_x + 8 >= enemies[i].x && hero.beam_x <= enemies[i].x + 12 &&
                    hero.beam_y + 8 >= enemies[i].y && hero.beam_y <= enemies[i].y + 12) {
                    enemies[i].hp = (enemies[i].hp > 2) ? enemies[i].hp - 2 : 0;
                    if (enemies[i].hp == 0) {
                        enemies[i].active = 0;
                        item_drop_spawn(enemies[i].x, enemies[i].y, DROP_COIN);
                    }
                    enemies[i].hurt_timer = 12;
                    sfx_play(SFX_ENEMY_HIT, 3);
                    hero.beam_active = 0;
                    break;
                }
            }
            // Beam hits Boss
            if (dungeon_boss.active && dungeon_boss.hurt_timer == 0 && hero.beam_active) {
                unsigned char bw = (dungeon_boss.type == BOSS_SKELETON_KING) ? 16 : 30;
                unsigned char bh = (dungeon_boss.type == BOSS_SKELETON_KING) ? 16 : 30;
                if (hero.beam_x + 8 >= dungeon_boss.x && hero.beam_x <= dungeon_boss.x + bw &&
                    hero.beam_y + 8 >= dungeon_boss.y && hero.beam_y <= dungeon_boss.y + bh) {
                    boss_take_damage(2);
                    hero.beam_active = 0;
                }
            }
        }
    }

    // Attacking state
    if (hero.is_attacking) {
        hero.attack_timer--;
        check_sword_hit();
        if (hero.attack_timer == 0) {
            hero.is_attacking = 0;
        }
        return;
    }

    // Button A: Sword Attack
    if (pad_new & PAD_A) {
        hero.is_attacking = 1;
        hero.attack_timer = 10;
        sfx_play(SFX_SWORD_SLASH, 3);
        check_sword_hit();

        // Shoot sword beam if Silver Blade at full HP, or Flame Excalibur always!
        if ((hero.weapon_tier == WEAPON_SILVER_BLADE && hero.hp == hero.max_hp) ||
            (hero.weapon_tier == WEAPON_FLAME_EXCALIBUR)) {
            spawn_sword_beam();
        }
        return;
    }

    // Button B: Use Potion
    if (pad_new & PAD_B) {
        player_use_potion();
    }

    // Movement D-Pad
    hero.is_moving = 0;
    if (pad & PAD_UP) {
        hero.dir = DIR_UP;
        hero.is_moving = 1;
        if (new_y > 32) new_y -= speed;
    } else if (pad & PAD_DOWN) {
        hero.dir = DIR_DOWN;
        hero.is_moving = 1;
        if (new_y < 210) new_y += speed;
    }

    if (pad & PAD_LEFT) {
        hero.dir = DIR_LEFT;
        hero.is_moving = 1;
        if (new_x > 4) new_x -= speed;
    } else if (pad & PAD_RIGHT) {
        hero.dir = DIR_RIGHT;
        hero.is_moving = 1;
        if (new_x < 236) new_x += speed;
    }

    if (hero.is_moving) {
        if (can_move_to(new_x, hero.y)) {
            hero.x = new_x;
        }
        if (can_move_to(hero.x, new_y)) {
            hero.y = new_y;
        }

        hero.anim_timer++;
        if (hero.anim_timer >= 8) {
            hero.anim_timer = 0;
            hero.anim_frame ^= 1;
        }
    }

    // Spike Trap Check (Dragon Armor is immune!)
    if (spike_state == 1 && hero.invulnerable == 0 && hero.armor_tier < ARMOR_DRAGON_GOLD) {
        unsigned char tile = dungeon_get_tile_at_pixel(hero.x + 8, hero.y + 12);
        if (tile == TILE_SPIKES) {
            player_take_damage(1, hero.x, hero.y);
        }
    }

    // Seamless Room Transitions:
    // North Door
    if (hero.y <= 33) {
        if (current_room_id == 1) dungeon_load_room(3);
        else if (current_room_id == 2) dungeon_load_room(0);
        else if (current_room_id == 4) dungeon_load_room(5);
        hero.y = 195;
    }
    // South Door
    else if (hero.y >= 204) {
        if (current_room_id == 0) dungeon_load_room(2);
        else if (current_room_id == 3) dungeon_load_room(1);
        else if (current_room_id == 5) dungeon_load_room(4);
        hero.y = 40;
    }
    // West Door
    else if (hero.x <= 8) {
        if (current_room_id == 1) dungeon_load_room(0);
        else if (current_room_id == 4) dungeon_load_room(2);
        else if (current_room_id == 3) dungeon_load_room(5);
        hero.x = 224;
    }
    // East Door
    else if (hero.x >= 232) {
        if (current_room_id == 0) dungeon_load_room(1);
        else if (current_room_id == 2) dungeon_load_room(4);
        else if (current_room_id == 5) dungeon_load_room(3);
        hero.x = 16;
    }
}

void player_render(void) {
    const unsigned char *metaspr = HERO_DOWN_STAND;

    if (hero.invulnerable > 0 && (hero.invulnerable & 2)) {
        return;
    }

    if (hero.dir == DIR_DOWN) {
        metaspr = hero.anim_frame ? HERO_DOWN_WALK : HERO_DOWN_STAND;
    } else if (hero.dir == DIR_UP) {
        metaspr = HERO_UP_STAND;
    } else if (hero.dir == DIR_RIGHT) {
        metaspr = HERO_RIGHT_STAND;
    } else if (hero.dir == DIR_LEFT) {
        metaspr = HERO_LEFT_STAND;
    }

    oam_meta_spr(hero.x, hero.y, metaspr);

    // Sword Slash Attack Animation
    if (hero.is_attacking) {
        if (hero.dir == DIR_DOWN) {
            oam_spr(hero.x + 4, hero.y + 14, 0x12, 0);
            oam_spr(hero.x + 4, hero.y + 18, 0x11, 0);
        } else if (hero.dir == DIR_UP) {
            oam_spr(hero.x + 4, hero.y - 10, 0x13, 0);
            oam_spr(hero.x + 4, hero.y - 14, 0x11, 0);
        } else if (hero.dir == DIR_RIGHT) {
            oam_spr(hero.x + 14, hero.y + 4, 0x10, 0);
            oam_spr(hero.x + 18, hero.y + 4, 0x11, 0);
        } else if (hero.dir == DIR_LEFT) {
            oam_spr(hero.x - 10, hero.y + 4, 0x10, OAM_FLIP_H);
            oam_spr(hero.x - 14, hero.y + 4, 0x11, OAM_FLIP_H);
        }
    }

    // Sword Beam Rendering
    if (hero.beam_active) {
        oam_spr(hero.beam_x, hero.beam_y, 0x14, 0);
    }
}

void player_take_damage(unsigned char dmg, unsigned char source_x, unsigned char source_y) {
    if (hero.invulnerable > 0) return;

    // Armor damage reduction
    if (hero.armor_tier == ARMOR_DRAGON_GOLD && dmg > 2) {
        dmg -= 2;
    } else if (hero.armor_tier == ARMOR_PALADIN_STEEL && dmg > 1) {
        dmg -= 1;
    } else if (hero.armor_tier >= ARMOR_PALADIN_STEEL && dmg == 1) {
        // Small 50% chance block
        if ((hero.x + hero.y) & 1) dmg = 0;
    }

    if (dmg == 0) return;

    if (hero.hp <= dmg) {
        hero.hp = 0;
    } else {
        hero.hp -= dmg;
    }

    hero.invulnerable = 30;
    sfx_play(SFX_HERO_HURT, 3);

    if (hero.x < source_x) hero.knockback_x = -4;
    else if (hero.x > source_x) hero.knockback_x = 4;
    else hero.knockback_x = 0;

    if (hero.y < source_y) hero.knockback_y = -4;
    else if (hero.y > source_y) hero.knockback_y = 4;
    else hero.knockback_y = 0;
}

void player_heal(unsigned char amount) {
    hero.hp += amount;
    if (hero.hp > hero.max_hp) hero.hp = hero.max_hp;
    sfx_play(SFX_COIN, 1);
}

void player_add_gold(unsigned int amount) {
    hero.gold += amount;
    if (hero.gold > 9999) hero.gold = 9999;
}

void player_add_key(void) {
    if (hero.keys < 9) hero.keys++;
    sfx_play(SFX_KEY_CHEST, 0);
}

void player_use_potion(void) {
    if (hero.potions > 0 && hero.hp < hero.max_hp) {
        hero.potions--;
        hero.hp = hero.max_hp;
        sfx_play(SFX_KEY_CHEST, 0);
    }
}

void player_equip_weapon(unsigned char tier) {
    hero.weapon_tier = tier;
    sfx_play(SFX_DOOR_UNLOCK, 0);
}

void player_equip_armor(unsigned char tier) {
    hero.armor_tier = tier;
    player_update_palette();
    sfx_play(SFX_DOOR_UNLOCK, 0);
}
