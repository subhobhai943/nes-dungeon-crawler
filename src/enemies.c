#include "../include/neslib.h"
#include "../include/enemies.h"
#include "../include/player.h"
#include "../include/dungeon.h"
#include "../include/audio.h"

Enemy enemies[MAX_ENEMIES];
Projectile projectiles[MAX_PROJECTILES];
ItemDrop item_drops[MAX_DROPS];
Boss dungeon_boss;

// Metasprite: Slime (16x16: [dx, dy, tile, attr])
static const unsigned char METASPR_SLIME_IDLE[] = {
    0, 0, 0x20, 0,
    8, 0, 0x21, 0,
    0, 8, 0x20, OAM_FLIP_V,
    8, 8, 0x21, OAM_FLIP_V,
    0, 0x80
};

static const unsigned char METASPR_SLIME_JUMP[] = {
    0, 0, 0x22, 0,
    8, 0, 0x23, 0,
    0, 8, 0x22, OAM_FLIP_V,
    8, 8, 0x23, OAM_FLIP_V,
    0, 0x80
};

// Metasprite: Skeleton (16x16)
static const unsigned char METASPR_SKELETON_STAND[] = {
    0, 0, 0x24, 0,
    8, 0, 0x25, 0,
    0, 8, 0x26, 0,
    8, 8, 0x27, 0,
    0, 0x80
};

static const unsigned char METASPR_SKELETON_WALK[] = {
    0, 0, 0x25, OAM_FLIP_H,
    8, 0, 0x24, OAM_FLIP_H,
    0, 8, 0x27, OAM_FLIP_H,
    8, 8, 0x26, OAM_FLIP_H,
    0, 0x80
};

// Metasprite: Dark Knight (16x16)
static const unsigned char METASPR_KNIGHT_STAND[] = {
    0, 0, 0x28, 0,
    8, 0, 0x29, 0,
    0, 8, 0x2A, 0,
    8, 8, 0x2B, 0,
    0, 0x80
};

// Metasprite: Gorgon Dragon Boss (32x32 = 16 8x8 tiles)
static const unsigned char METASPR_BOSS[] = {
    0,  0, 0x30, 0,   8,  0, 0x31, 0,  16,  0, 0x32, 0,  24,  0, 0x33, 0,
    0,  8, 0x34, 0,   8,  8, 0x35, 0,  16,  8, 0x36, 0,  24,  8, 0x37, 0,
    0, 16, 0x38, 0,   8, 16, 0x39, 0,  16, 16, 0x3A, 0,  24, 16, 0x3B, 0,
    0, 24, 0x3C, 0,   8, 24, 0x3D, 0,  16, 24, 0x3E, 0,  24, 24, 0x3F, 0,
    0, 0x80
};

void enemies_init(void) {
    enemies_clear();
    dungeon_boss.active = 0;
}

void enemies_clear(void) {
    unsigned char i;
    for (i = 0; i < MAX_ENEMIES; i++) {
        enemies[i].active = 0;
        enemies[i].type = ENEMY_NONE;
    }
    for (i = 0; i < MAX_PROJECTILES; i++) {
        projectiles[i].active = 0;
    }
    for (i = 0; i < MAX_DROPS; i++) {
        item_drops[i].active = 0;
    }
}

void enemies_spawn_room(unsigned char room_id) {
    unsigned char i;
    // Preset enemy locations per room
    if (room_id == 0) {
        // Room 0: 2 Slimes
        enemies[0].active = 1; enemies[0].type = ENEMY_SLIME; enemies[0].x = 64; enemies[0].y = 96; enemies[0].hp = 2;
        enemies[1].active = 1; enemies[1].type = ENEMY_SLIME; enemies[1].x = 180; enemies[1].y = 120; enemies[1].hp = 2;
    } else if (room_id == 1) {
        // Room 1: 2 Skeletons
        enemies[0].active = 1; enemies[0].type = ENEMY_SKELETON; enemies[0].x = 160; enemies[0].y = 80; enemies[0].hp = 3;
        enemies[1].active = 1; enemies[1].type = ENEMY_SKELETON; enemies[1].x = 80; enemies[1].y = 140; enemies[1].hp = 3;
    } else if (room_id == 2) {
        // Room 2: 1 Slime, 1 Skeleton
        enemies[0].active = 1; enemies[0].type = ENEMY_SLIME; enemies[0].x = 100; enemies[0].y = 170; enemies[0].hp = 2;
        enemies[1].active = 1; enemies[1].type = ENEMY_SKELETON; enemies[1].x = 100; enemies[1].y = 90; enemies[1].hp = 3;
    } else if (room_id == 3) {
        // Room 3: 1 Dark Knight, 1 Skeleton
        enemies[0].active = 1; enemies[0].type = ENEMY_KNIGHT; enemies[0].x = 120; enemies[0].y = 180; enemies[0].hp = 4;
        enemies[1].active = 1; enemies[1].type = ENEMY_SKELETON; enemies[1].x = 80; enemies[1].y = 140; enemies[1].hp = 3;
    } else if (room_id == 4) {
        // Room 4: 2 Slimes, 1 Skeleton
        enemies[0].active = 1; enemies[0].type = ENEMY_SLIME; enemies[0].x = 70; enemies[0].y = 70; enemies[0].hp = 2;
        enemies[1].active = 1; enemies[1].type = ENEMY_SLIME; enemies[1].x = 160; enemies[1].y = 70; enemies[1].hp = 2;
        enemies[2].active = 1; enemies[2].type = ENEMY_SKELETON; enemies[2].x = 120; enemies[2].y = 140; enemies[2].hp = 3;
    } else if (room_id == 5) {
        // Room 5: 2 Dark Knights
        enemies[0].active = 1; enemies[0].type = ENEMY_KNIGHT; enemies[0].x = 80; enemies[0].y = 90; enemies[0].hp = 4;
        enemies[1].active = 1; enemies[1].type = ENEMY_KNIGHT; enemies[1].x = 160; enemies[1].y = 90; enemies[1].hp = 4;
    } else if (room_id == 6) {
        // Room 6: 1 Dark Knight, 1 Skeleton
        enemies[0].active = 1; enemies[0].type = ENEMY_KNIGHT; enemies[0].x = 100; enemies[0].y = 120; enemies[0].hp = 4;
        enemies[1].active = 1; enemies[1].type = ENEMY_SKELETON; enemies[1].x = 150; enemies[1].y = 120; enemies[1].hp = 3;
    }

    for (i = 0; i < MAX_ENEMIES; i++) {
        if (enemies[i].active) {
            enemies[i].timer = 0;
            enemies[i].hurt_timer = 0;
            enemies[i].anim_frame = 0;
            enemies[i].attack_cooldown = 30;
        }
    }
}

void enemies_update(void) {
    unsigned char i;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) continue;

        if (enemies[i].hurt_timer > 0) {
            enemies[i].hurt_timer--;
        }

        enemies[i].timer++;

        // Enemy AI behavior
        if (enemies[i].type == ENEMY_SLIME) {
            // Slimes hop towards player periodically
            if ((enemies[i].timer % 40) == 0) {
                enemies[i].anim_frame = 1;
                if (enemies[i].x < hero.x) enemies[i].x += 4;
                else if (enemies[i].x > hero.x) enemies[i].x -= 4;

                if (enemies[i].y < hero.y) enemies[i].y += 4;
                else if (enemies[i].y > hero.y) enemies[i].y -= 4;
            } else if ((enemies[i].timer % 40) == 10) {
                enemies[i].anim_frame = 0;
            }
        } else if (enemies[i].type == ENEMY_SKELETON) {
            // Skeletons patrol and charge along straight axes
            if ((enemies[i].timer % 8) == 0) {
                enemies[i].anim_frame ^= 1;
                if (enemies[i].x < hero.x) enemies[i].x += 1;
                else if (enemies[i].x > hero.x) enemies[i].x -= 1;

                if (enemies[i].y < hero.y) enemies[i].y += 1;
                else if (enemies[i].y > hero.y) enemies[i].y -= 1;
            }
        } else if (enemies[i].type == ENEMY_KNIGHT) {
            // Dark Knights move slowly and fire magic projectiles
            if ((enemies[i].timer % 12) == 0) {
                if (enemies[i].x < hero.x) enemies[i].x += 1;
                else if (enemies[i].x > hero.x) enemies[i].x -= 1;
            }

            if (enemies[i].attack_cooldown > 0) {
                enemies[i].attack_cooldown--;
            } else {
                // Shoot projectile towards hero
                signed char p_vx = (hero.x > enemies[i].x) ? 2 : -2;
                signed char p_vy = (hero.y > enemies[i].y) ? 2 : -2;
                projectile_spawn(enemies[i].x + 4, enemies[i].y + 4, p_vx, p_vy);
                enemies[i].attack_cooldown = 90; // every 1.5s
                sfx_play(SFX_FIREBALL, 3);
            }
        }

        // Damage Player on contact
        if (hero.invulnerable == 0) {
            if (hero.x + 12 >= enemies[i].x && hero.x <= enemies[i].x + 12 &&
                hero.y + 12 >= enemies[i].y && hero.y <= enemies[i].y + 12) {
                unsigned char dmg = (enemies[i].type == ENEMY_KNIGHT) ? 2 : 1;
                player_take_damage(dmg, enemies[i].x, enemies[i].y);
            }
        }
    }
}

void enemies_render(void) {
    unsigned char i;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) continue;

        // Hurt blinking
        if (enemies[i].hurt_timer > 0 && (enemies[i].hurt_timer & 2)) {
            continue;
        }

        if (enemies[i].type == ENEMY_SLIME) {
            oam_meta_spr(enemies[i].x, enemies[i].y, enemies[i].anim_frame ? METASPR_SLIME_JUMP : METASPR_SLIME_IDLE);
        } else if (enemies[i].type == ENEMY_SKELETON) {
            oam_meta_spr(enemies[i].x, enemies[i].y, enemies[i].anim_frame ? METASPR_SKELETON_WALK : METASPR_SKELETON_STAND);
        } else if (enemies[i].type == ENEMY_KNIGHT) {
            oam_meta_spr(enemies[i].x, enemies[i].y, METASPR_KNIGHT_STAND);
        }
    }
}

// ----------------------------------------------------------------------------
// PROJECTILES
// ----------------------------------------------------------------------------
void projectile_spawn(unsigned char x, unsigned char y, signed char vx, signed char vy) {
    unsigned char i;
    for (i = 0; i < MAX_PROJECTILES; i++) {
        if (!projectiles[i].active) {
            projectiles[i].active = 1;
            projectiles[i].x = x;
            projectiles[i].y = y;
            projectiles[i].vx = vx;
            projectiles[i].vy = vy;
            projectiles[i].timer = 60;
            break;
        }
    }
}

void projectiles_update(void) {
    unsigned char i;
    for (i = 0; i < MAX_PROJECTILES; i++) {
        if (!projectiles[i].active) continue;

        projectiles[i].x += projectiles[i].vx;
        projectiles[i].y += projectiles[i].vy;

        if (projectiles[i].timer > 0) projectiles[i].timer--;
        if (projectiles[i].timer == 0 ||
            projectiles[i].x < 8 || projectiles[i].x > 240 ||
            projectiles[i].y < 36 || projectiles[i].y > 216) {
            projectiles[i].active = 0;
            continue;
        }

        // Hit player check
        if (hero.invulnerable == 0) {
            if (hero.x + 12 >= projectiles[i].x && hero.x <= projectiles[i].x + 6 &&
                hero.y + 12 >= projectiles[i].y && hero.y <= projectiles[i].y + 6) {
                player_take_damage(1, projectiles[i].x, projectiles[i].y);
                projectiles[i].active = 0;
            }
        }
    }
}

void projectiles_render(void) {
    unsigned char i;
    for (i = 0; i < MAX_PROJECTILES; i++) {
        if (projectiles[i].active) {
            oam_spr(projectiles[i].x, projectiles[i].y, 0x45, 0); // Fireball sprite
        }
    }
}

// ----------------------------------------------------------------------------
// ITEM DROPS
// ----------------------------------------------------------------------------
void item_drop_spawn(unsigned char x, unsigned char y, unsigned char type) {
    unsigned char i;
    for (i = 0; i < MAX_DROPS; i++) {
        if (!item_drops[i].active) {
            item_drops[i].active = 1;
            item_drops[i].type = type;
            item_drops[i].x = x;
            item_drops[i].y = y;
            item_drops[i].timer = 200; // Despawn timer
            break;
        }
    }
}

void item_drops_update(void) {
    unsigned char i;
    for (i = 0; i < MAX_DROPS; i++) {
        if (!item_drops[i].active) continue;

        if (item_drops[i].timer > 0) item_drops[i].timer--;
        if (item_drops[i].timer == 0) {
            item_drops[i].active = 0;
            continue;
        }

        // Collection check by Player
        if (hero.x + 14 >= item_drops[i].x && hero.x <= item_drops[i].x + 8 &&
            hero.y + 14 >= item_drops[i].y && hero.y <= item_drops[i].y + 8) {
            if (item_drops[i].type == DROP_HEART) {
                player_heal(2);
            } else if (item_drops[i].type == DROP_KEY) {
                player_add_key();
            } else if (item_drops[i].type == DROP_GEM) {
                player_add_gold(100);
                sfx_play(SFX_COIN, 1);
            } else if (item_drops[i].type == DROP_COIN) {
                player_add_gold(20);
                sfx_play(SFX_COIN, 1);
            } else if (item_drops[i].type == DROP_POTION) {
                if (hero.potions < 3) hero.potions++;
                player_heal(hero.max_hp);
            }
            item_drops[i].active = 0;
        }
    }
}

void item_drops_render(void) {
    unsigned char i;
    unsigned char tile_id;
    for (i = 0; i < MAX_DROPS; i++) {
        if (!item_drops[i].active) continue;

        // Despawn blink
        if (item_drops[i].timer < 40 && (item_drops[i].timer & 2)) continue;

        tile_id = 0x40; // Heart
        if (item_drops[i].type == DROP_KEY) tile_id = 0x41;
        else if (item_drops[i].type == DROP_GEM) tile_id = 0x42;
        else if (item_drops[i].type == DROP_COIN) tile_id = 0x43;
        else if (item_drops[i].type == DROP_POTION) tile_id = 0x44;

        oam_spr(item_drops[i].x, item_drops[i].y, tile_id, 0);
    }
}

// ----------------------------------------------------------------------------
// BOSS: GORGON DRAGON
// ----------------------------------------------------------------------------
void boss_init(void) {
    dungeon_boss.active = 1;
    dungeon_boss.x = 112;
    dungeon_boss.y = 50;
    dungeon_boss.hp = 16;
    dungeon_boss.max_hp = 16;
    dungeon_boss.phase = 1;
    dungeon_boss.timer = 0;
    dungeon_boss.attack_timer = 40;
    dungeon_boss.hurt_timer = 0;
    dungeon_boss.vx = 1;
}

void boss_update(void) {
    if (!dungeon_boss.active) return;

    if (dungeon_boss.hurt_timer > 0) {
        dungeon_boss.hurt_timer--;
    }

    dungeon_boss.timer++;

    // Boss Movement
    dungeon_boss.x += dungeon_boss.vx;
    if (dungeon_boss.x >= 180) {
        dungeon_boss.vx = -1;
    } else if (dungeon_boss.x <= 40) {
        dungeon_boss.vx = 1;
    }

    // Boss Phase Logic
    if (dungeon_boss.hp <= 5) {
        dungeon_boss.phase = 3; // Enraged
    } else if (dungeon_boss.hp <= 10) {
        dungeon_boss.phase = 2;
    }

    // Attack Cooldown
    if (dungeon_boss.attack_timer > 0) {
        dungeon_boss.attack_timer--;
    } else {
        // Fireball spread
        projectile_spawn(dungeon_boss.x + 12, dungeon_boss.y + 24, 0, 2);
        if (dungeon_boss.phase >= 2) {
            projectile_spawn(dungeon_boss.x + 8, dungeon_boss.y + 24, -1, 2);
            projectile_spawn(dungeon_boss.x + 16, dungeon_boss.y + 24, 1, 2);
        }
        sfx_play(SFX_FIREBALL, 3);
        dungeon_boss.attack_timer = (dungeon_boss.phase == 3) ? 35 : 60;
    }

    // Boss Body Collision with Player
    if (hero.invulnerable == 0) {
        if (hero.x + 12 >= dungeon_boss.x && hero.x <= dungeon_boss.x + 28 &&
            hero.y + 12 >= dungeon_boss.y && hero.y <= dungeon_boss.y + 28) {
            player_take_damage(2, dungeon_boss.x + 16, dungeon_boss.y + 16);
        }
    }
}

void boss_take_damage(unsigned char dmg) {
    if (dungeon_boss.hurt_timer > 0) return;

    if (dungeon_boss.hp <= dmg) {
        dungeon_boss.hp = 0;
        dungeon_boss.active = 0;
        sfx_play(SFX_BOSS_ROAR, 3);
        music_play(MUSIC_VICTORY);

        // Spawn stairs to win the game!
        room_tiles[5][7] = TILE_STAIRS;
        room_tiles[5][8] = TILE_STAIRS;
        item_drop_spawn(112, 100, DROP_GEM);
        item_drop_spawn(128, 100, DROP_GEM);
        player_add_gold(500);
    } else {
        dungeon_boss.hp -= dmg;
        dungeon_boss.hurt_timer = 20;
        sfx_play(SFX_BOSS_ROAR, 3);
    }
}

void boss_render(void) {
    if (!dungeon_boss.active) return;

    if (dungeon_boss.hurt_timer > 0 && (dungeon_boss.hurt_timer & 2)) {
        return;
    }

    oam_meta_spr(dungeon_boss.x, dungeon_boss.y, METASPR_BOSS);
}
