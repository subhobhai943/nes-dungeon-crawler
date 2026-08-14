#include "../include/neslib.h"
#include "../include/enemies.h"
#include "../include/player.h"
#include "../include/dungeon.h"
#include "../include/audio.h"

Enemy enemies[MAX_ENEMIES];
Projectile projectiles[MAX_PROJECTILES];
ItemDrop item_drops[MAX_DROPS];
Boss dungeon_boss;

// Metasprites
// Slime (16x16)
static const unsigned char SPR_SLIME[] = {
    0, 0, 0x20, 1,
    8, 0, 0x21, 1,
    0, 8, 0x22, 1,
    8, 8, 0x23, 1,
    0, 0x80
};

// Skeleton (16x16)
static const unsigned char SPR_SKELETON[] = {
    0, 0, 0x24, 1,
    8, 0, 0x25, 1,
    0, 8, 0x26, 1,
    8, 8, 0x27, 1,
    0, 0x80
};

// Dark Knight (16x16)
static const unsigned char SPR_KNIGHT[] = {
    0, 0, 0x28, 1,
    8, 0, 0x29, 1,
    0, 8, 0x2A, 1,
    8, 8, 0x2B, 1,
    0, 0x80
};

// Bat (16x8)
static const unsigned char SPR_BAT_A[] = {
    0, 0, 0x2C, 1,
    8, 0, 0x2C, OAM_FLIP_H | 1,
    0, 0x80
};
static const unsigned char SPR_BAT_B[] = {
    0, 0, 0x2D, 1,
    8, 0, 0x2D, OAM_FLIP_H | 1,
    0, 0x80
};

// Fire Demon (16x16)
static const unsigned char SPR_FIRE_DEMON[] = {
    0, 0, 0x2E, 1,
    8, 0, 0x2E, OAM_FLIP_H | 1,
    0, 8, 0x2F, 1,
    8, 8, 0x2F, OAM_FLIP_H | 1,
    0, 0x80
};

// Skeleton King Boss (16x16)
static const unsigned char SPR_SKELETON_KING[] = {
    0, 0, 0x30, 3,
    8, 0, 0x31, 3,
    0, 8, 0x32, 3,
    8, 8, 0x33, 3,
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
    }
    for (i = 0; i < MAX_PROJECTILES; i++) {
        projectiles[i].active = 0;
    }
    for (i = 0; i < MAX_DROPS; i++) {
        item_drops[i].active = 0;
    }
}

void enemies_spawn_room(unsigned char floor_id, unsigned char room_id) {
    unsigned char i;
    enemies_clear();

    if (room_id == 0) {
        // Chamber 0: 2 simple enemies
        enemies[0].active = 1;
        enemies[0].type = (floor_id == 0) ? ENEMY_SLIME : ((floor_id == 1) ? ENEMY_BAT : ENEMY_KNIGHT);
        enemies[0].x = 60; enemies[0].y = 80;
        enemies[0].hp = 2 + floor_id; enemies[0].max_hp = 2 + floor_id;
        enemies[0].timer = 0; enemies[0].hurt_timer = 0;

        enemies[1].active = 1;
        enemies[1].type = (floor_id == 0) ? ENEMY_SLIME : ((floor_id == 1) ? ENEMY_FIRE_DEMON : ENEMY_KNIGHT);
        enemies[1].x = 180; enemies[1].y = 150;
        enemies[1].hp = 2 + floor_id; enemies[1].max_hp = 2 + floor_id;
        enemies[1].timer = 30; enemies[1].hurt_timer = 0;
    }
    else if (room_id == 1) {
        // Chamber 1
        enemies[0].active = 1;
        enemies[0].type = (floor_id == 0) ? ENEMY_SKELETON : ((floor_id == 1) ? ENEMY_GHOUL : ENEMY_KNIGHT);
        enemies[0].x = 70; enemies[0].y = 80;
        enemies[0].hp = 3 + floor_id; enemies[0].max_hp = 3 + floor_id;
        enemies[0].timer = 0; enemies[0].hurt_timer = 0;

        enemies[1].active = 1;
        enemies[1].type = (floor_id == 0) ? ENEMY_SKELETON : ((floor_id == 1) ? ENEMY_FIRE_DEMON : ENEMY_KNIGHT);
        enemies[1].x = 170; enemies[1].y = 80;
        enemies[1].hp = 3 + floor_id; enemies[1].max_hp = 3 + floor_id;
        enemies[1].timer = 20; enemies[1].hurt_timer = 0;

        enemies[2].active = 1;
        enemies[2].type = ENEMY_BAT;
        enemies[2].x = 120; enemies[2].y = 150;
        enemies[2].hp = 1; enemies[2].max_hp = 1;
        enemies[2].timer = 40; enemies[2].hurt_timer = 0;
    }
    else if (room_id == 2) {
        // Chamber 2 (Trap room)
        for (i = 0; i < 3; i++) {
            enemies[i].active = 1;
            enemies[i].type = (floor_id == 0) ? ENEMY_BAT : ((floor_id == 1) ? ENEMY_FIRE_DEMON : ENEMY_GHOUL);
            enemies[i].x = 50 + (i * 70);
            enemies[i].y = 100 + (i * 30);
            enemies[i].hp = 2; enemies[i].max_hp = 2;
            enemies[i].timer = i * 25; enemies[i].hurt_timer = 0;
        }
    }
    else if (room_id == 3) {
        // Chamber 3 (Mini-Boss / Elite guards)
        enemies[0].active = 1;
        enemies[0].type = (floor_id == 0) ? ENEMY_KNIGHT : ((floor_id == 1) ? ENEMY_FIRE_DEMON : ENEMY_KNIGHT);
        enemies[0].x = 80; enemies[0].y = 90;
        enemies[0].hp = 4 + floor_id * 2; enemies[0].max_hp = 4 + floor_id * 2;
        enemies[0].timer = 0; enemies[0].hurt_timer = 0;

        enemies[1].active = 1;
        enemies[1].type = (floor_id == 0) ? ENEMY_SKELETON : ((floor_id == 1) ? ENEMY_GHOUL : ENEMY_KNIGHT);
        enemies[1].x = 160; enemies[1].y = 90;
        enemies[1].hp = 4 + floor_id * 2; enemies[1].max_hp = 4 + floor_id * 2;
        enemies[1].timer = 30; enemies[1].hurt_timer = 0;
    }
    else if (room_id == 4) {
        // Chamber 4 (Vault)
        for (i = 0; i < 4; i++) {
            enemies[i].active = 1;
            enemies[i].type = (floor_id == 0) ? ENEMY_SLIME : ((floor_id == 1) ? ENEMY_BAT : ENEMY_FIRE_DEMON);
            enemies[i].x = 40 + (i * 55);
            enemies[i].y = 70 + ((i & 1) * 80);
            enemies[i].hp = 2 + floor_id; enemies[i].max_hp = 2 + floor_id;
            enemies[i].timer = i * 15; enemies[i].hurt_timer = 0;
        }
    }
    else if (room_id == 5) {
        // Boss Room!
        if (floor_id == 0) boss_spawn(BOSS_SKELETON_KING);
        else if (floor_id == 1) boss_spawn(BOSS_MAGMA_GOLEM);
        else boss_spawn(BOSS_GORGON_DRAGON);
    }
}

void projectile_spawn(unsigned char x, unsigned char y, signed char vx, signed char vy, unsigned char is_boulder) {
    unsigned char i;
    for (i = 0; i < MAX_PROJECTILES; i++) {
        if (!projectiles[i].active) {
            projectiles[i].active = 1;
            projectiles[i].x = x;
            projectiles[i].y = y;
            projectiles[i].vx = vx;
            projectiles[i].vy = vy;
            projectiles[i].timer = 80;
            projectiles[i].is_boulder = is_boulder;
            sfx_play(SFX_ENEMY_HIT, 1);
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
        projectiles[i].timer--;

        if (projectiles[i].timer == 0 ||
            projectiles[i].x < 8 || projectiles[i].x > 240 ||
            projectiles[i].y < 36 || projectiles[i].y > 216) {
            projectiles[i].active = 0;
            continue;
        }

        // Check collision with Player
        if (hero.invulnerable == 0) {
            if (projectiles[i].x + 8 >= hero.x + 2 && projectiles[i].x <= hero.x + 14 &&
                projectiles[i].y + 8 >= hero.y + 2 && projectiles[i].y <= hero.y + 14) {
                
                // Shield token deflection check (if facing opposite projectile)
                if (hero.has_shield_token &&
                    ((hero.dir == DIR_UP && projectiles[i].vy > 0) ||
                     (hero.dir == DIR_DOWN && projectiles[i].vy < 0) ||
                     (hero.dir == DIR_LEFT && projectiles[i].vx > 0) ||
                     (hero.dir == DIR_RIGHT && projectiles[i].vx < 0))) {
                    sfx_play(SFX_SWORD_SLASH, 2);
                    projectiles[i].active = 0;
                } else {
                    player_take_damage(projectiles[i].is_boulder ? 2 : 1, projectiles[i].x, projectiles[i].y);
                    projectiles[i].active = 0;
                }
            }
        }
    }
}

void projectiles_render(void) {
    unsigned char i;
    for (i = 0; i < MAX_PROJECTILES; i++) {
        if (!projectiles[i].active) continue;
        oam_spr(projectiles[i].x, projectiles[i].y, 0x59, 2);
    }
}

void item_drop_spawn(unsigned char x, unsigned char y, unsigned char type) {
    unsigned char i;
    for (i = 0; i < MAX_DROPS; i++) {
        if (!item_drops[i].active) {
            item_drops[i].active = 1;
            item_drops[i].type = type;
            item_drops[i].x = x;
            item_drops[i].y = y;
            item_drops[i].timer = 200;
            break;
        }
    }
}

void item_drops_update(void) {
    unsigned char i;
    for (i = 0; i < MAX_DROPS; i++) {
        if (!item_drops[i].active) continue;

        item_drops[i].timer--;
        if (item_drops[i].timer == 0) {
            item_drops[i].active = 0;
            continue;
        }

        // Pickup collision with hero
        if (hero.x + 14 >= item_drops[i].x && hero.x <= item_drops[i].x + 10 &&
            hero.y + 14 >= item_drops[i].y && hero.y <= item_drops[i].y + 10) {
            
            switch (item_drops[i].type) {
                case DROP_HEART:
                    player_heal(2);
                    break;
                case DROP_COIN:
                    player_add_gold(10);
                    sfx_play(SFX_COIN, 1);
                    break;
                case DROP_GEM:
                    player_add_gold(50);
                    sfx_play(SFX_COIN, 1);
                    break;
                case DROP_KEY:
                    player_add_key();
                    break;
                case DROP_POTION:
                    if (hero.potions < 3) hero.potions++;
                    sfx_play(SFX_KEY_CHEST, 0);
                    break;
                case DROP_SWORD_SILVER:
                    player_equip_weapon(WEAPON_SILVER_BLADE);
                    break;
                case DROP_SWORD_EXCALIBUR:
                    player_equip_weapon(WEAPON_FLAME_EXCALIBUR);
                    break;
                case DROP_ARMOR_PALADIN:
                    player_equip_armor(ARMOR_PALADIN_STEEL);
                    break;
                case DROP_ARMOR_DRAGON:
                    player_equip_armor(ARMOR_DRAGON_GOLD);
                    break;
                case DROP_BOOTS:
                    hero.has_swift_boots = 1;
                    sfx_play(SFX_KEY_CHEST, 0);
                    break;
                case DROP_TOKEN_VALOR:
                    hero.has_valor_token = 1;
                    hero.max_hp = 8;
                    hero.hp = 8;
                    sfx_play(SFX_KEY_CHEST, 0);
                    break;
            }
            item_drops[i].active = 0;
        }
    }
}

void item_drops_render(void) {
    unsigned char i;
    unsigned char tile = 0x54;
    for (i = 0; i < MAX_DROPS; i++) {
        if (!item_drops[i].active) continue;

        switch (item_drops[i].type) {
            case DROP_HEART:          tile = 0x54; break;
            case DROP_KEY:            tile = 0x55; break;
            case DROP_GEM:            tile = 0x56; break;
            case DROP_COIN:           tile = 0x57; break;
            case DROP_POTION:         tile = 0x58; break;
            case DROP_SWORD_SILVER:
            case DROP_SWORD_EXCALIBUR:tile = 0x29; break;
            case DROP_ARMOR_PALADIN:
            case DROP_ARMOR_DRAGON:   tile = 0x2B; break;
            case DROP_BOOTS:          tile = 0x2D; break;
            case DROP_TOKEN_VALOR:    tile = 0x2E; break;
        }

        // Flashing when about to despawn
        if (item_drops[i].timer > 30 || (item_drops[i].timer & 2)) {
            oam_spr(item_drops[i].x, item_drops[i].y, tile, 2);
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

        // AI behavior by enemy type
        if (enemies[i].type == ENEMY_SLIME) {
            if ((enemies[i].timer & 31) == 0) {
                enemies[i].vx = (hero.x > enemies[i].x) ? 1 : -1;
                enemies[i].vy = (hero.y > enemies[i].y) ? 1 : -1;
            }
            if ((enemies[i].timer & 15) < 8) {
                enemies[i].x += enemies[i].vx;
                enemies[i].y += enemies[i].vy;
            }
        }
        else if (enemies[i].type == ENEMY_BAT) {
            // Erratic flying
            enemies[i].x += ((enemies[i].timer >> 2) & 1) ? 1 : -1;
            enemies[i].y += ((enemies[i].timer >> 3) & 1) ? 1 : -1;
        }
        else if (enemies[i].type == ENEMY_SKELETON || enemies[i].type == ENEMY_GHOUL) {
            // Corridor patrolling & charging
            if ((enemies[i].timer & 7) == 0) {
                if (hero.x > enemies[i].x) enemies[i].x++;
                else if (hero.x < enemies[i].x) enemies[i].x--;
                if (hero.y > enemies[i].y) enemies[i].y++;
                else if (hero.y < enemies[i].y) enemies[i].y--;
            }
        }
        else if (enemies[i].type == ENEMY_KNIGHT || enemies[i].type == ENEMY_FIRE_DEMON) {
            // Shoots projectiles
            if ((enemies[i].timer & 63) == 0) {
                signed char pvx = (hero.x > enemies[i].x) ? 2 : -2;
                signed char pvy = (hero.y > enemies[i].y) ? 2 : -2;
                projectile_spawn(enemies[i].x + 4, enemies[i].y + 4, pvx, pvy, 0);
            }
        }

        // Damage hero on contact
        if (hero.invulnerable == 0) {
            if (hero.x + 12 >= enemies[i].x && hero.x <= enemies[i].x + 12 &&
                hero.y + 12 >= enemies[i].y && hero.y <= enemies[i].y + 12) {
                player_take_damage(1, enemies[i].x, enemies[i].y);
            }
        }
    }
}

void enemies_render(void) {
    unsigned char i;
    for (i = 0; i < MAX_ENEMIES; i++) {
        if (!enemies[i].active) continue;
        if (enemies[i].hurt_timer > 0 && (enemies[i].hurt_timer & 2)) continue;

        switch (enemies[i].type) {
            case ENEMY_SLIME:
                oam_meta_spr(enemies[i].x, enemies[i].y, SPR_SLIME);
                break;
            case ENEMY_SKELETON:
                oam_meta_spr(enemies[i].x, enemies[i].y, SPR_SKELETON);
                break;
            case ENEMY_KNIGHT:
                oam_meta_spr(enemies[i].x, enemies[i].y, SPR_KNIGHT);
                break;
            case ENEMY_BAT:
                oam_meta_spr(enemies[i].x, enemies[i].y, (enemies[i].timer & 8) ? SPR_BAT_A : SPR_BAT_B);
                break;
            case ENEMY_FIRE_DEMON:
            case ENEMY_GHOUL:
                oam_meta_spr(enemies[i].x, enemies[i].y, SPR_FIRE_DEMON);
                break;
        }
    }
}

// Boss Implementation
void boss_spawn(unsigned char boss_type) {
    dungeon_boss.active = 1;
    dungeon_boss.type = boss_type;
    dungeon_boss.x = 112;
    dungeon_boss.y = 70;
    dungeon_boss.timer = 0;
    dungeon_boss.attack_timer = 0;
    dungeon_boss.hurt_timer = 0;
    dungeon_boss.phase = 1;
    dungeon_boss.vx = 1;
    dungeon_boss.vy = 0;

    if (boss_type == BOSS_SKELETON_KING) {
        dungeon_boss.hp = 12;
        dungeon_boss.max_hp = 12;
        music_play(MUSIC_BOSS1_SKELETON);
    } else if (boss_type == BOSS_MAGMA_GOLEM) {
        dungeon_boss.hp = 20;
        dungeon_boss.max_hp = 20;
        music_play(MUSIC_BOSS2_GOLEM);
    } else {
        dungeon_boss.hp = 28;
        dungeon_boss.max_hp = 28;
        music_play(MUSIC_BOSS3_FINAL);
    }
}

void boss_take_damage(unsigned char dmg) {
    if (dungeon_boss.hurt_timer > 0) return;

    if (dungeon_boss.hp <= dmg) {
        dungeon_boss.hp = 0;
        dungeon_boss.active = 0;
        sfx_play(SFX_BOSS_ROAR, 0);

        // Spawn Boss Rewards & Stairs
        if (dungeon_boss.type == BOSS_SKELETON_KING) {
            item_drop_spawn(112, 110, DROP_SWORD_SILVER);
            item_drop_spawn(130, 110, DROP_TOKEN_VALOR);
        } else if (dungeon_boss.type == BOSS_MAGMA_GOLEM) {
            item_drop_spawn(112, 110, DROP_ARMOR_PALADIN);
            item_drop_spawn(130, 110, DROP_BOOTS);
        } else {
            item_drop_spawn(112, 110, DROP_SWORD_EXCALIBUR);
            item_drop_spawn(130, 110, DROP_ARMOR_DRAGON);
        }

        // Place Victory Stairs at center of room (Tile row 5, col 7)
        room_tiles[5][7] = TILE_STAIRS;
        dungeon_render_room();
    } else {
        dungeon_boss.hp -= dmg;
        dungeon_boss.hurt_timer = 20;
        sfx_play(SFX_ENEMY_HIT, 3);
    }
}

void boss_update(void) {
    if (!dungeon_boss.active) return;

    if (dungeon_boss.hurt_timer > 0) {
        dungeon_boss.hurt_timer--;
    }

    dungeon_boss.timer++;

    if (dungeon_boss.type == BOSS_SKELETON_KING) {
        // Floor 1 Boss AI
        dungeon_boss.x += dungeon_boss.vx;
        if (dungeon_boss.x <= 40 || dungeon_boss.x >= 200) {
            dungeon_boss.vx = -dungeon_boss.vx;
        }

        // Periodically throws scythes
        if ((dungeon_boss.timer & 63) == 0) {
            projectile_spawn(dungeon_boss.x + 4, dungeon_boss.y + 12, 0, 2, 0);
        }
    }
    else if (dungeon_boss.type == BOSS_MAGMA_GOLEM) {
        // Floor 2 Boss AI: Magma tremors & boulders
        dungeon_boss.x += dungeon_boss.vx;
        if (dungeon_boss.x <= 30 || dungeon_boss.x >= 190) {
            dungeon_boss.vx = -dungeon_boss.vx;
        }

        if ((dungeon_boss.timer & 79) == 0) {
            projectile_spawn(dungeon_boss.x + 8, dungeon_boss.y + 20, -2, 2, 1);
            projectile_spawn(dungeon_boss.x + 16, dungeon_boss.y + 20, 2, 2, 1);
        }
    }
    else if (dungeon_boss.type == BOSS_GORGON_DRAGON) {
        // Floor 3 Final Boss AI: 3 Phases
        dungeon_boss.x += dungeon_boss.vx;
        if (dungeon_boss.x <= 20 || dungeon_boss.x >= 200) {
            dungeon_boss.vx = -dungeon_boss.vx;
        }

        // Phase 1, 2, 3 fire attack frequencies
        if ((dungeon_boss.timer & 47) == 0) {
            projectile_spawn(dungeon_boss.x + 12, dungeon_boss.y + 24, 0, 2, 0);
            if (dungeon_boss.hp < 18) {
                projectile_spawn(dungeon_boss.x + 8, dungeon_boss.y + 24, -2, 2, 0);
                projectile_spawn(dungeon_boss.x + 16, dungeon_boss.y + 24, 2, 2, 0);
            }
        }
    }

    // Boss damage on player contact
    if (hero.invulnerable == 0) {
        unsigned char bw = (dungeon_boss.type == BOSS_SKELETON_KING) ? 16 : 30;
        unsigned char bh = (dungeon_boss.type == BOSS_SKELETON_KING) ? 16 : 30;
        if (hero.x + 12 >= dungeon_boss.x && hero.x <= dungeon_boss.x + bw &&
            hero.y + 12 >= dungeon_boss.y && hero.y <= dungeon_boss.y + bh) {
            player_take_damage(2, dungeon_boss.x, dungeon_boss.y);
        }
    }
}

void boss_render(void) {
    unsigned char row, col;
    unsigned char tile_idx;
    if (!dungeon_boss.active) return;
    if (dungeon_boss.hurt_timer > 0 && (dungeon_boss.hurt_timer & 2)) return;

    if (dungeon_boss.type == BOSS_SKELETON_KING) {
        oam_meta_spr(dungeon_boss.x, dungeon_boss.y, SPR_SKELETON_KING);
    } else {
        // 32x32 Boss (4x4 8x8 tiles)
        unsigned char base_tile = (dungeon_boss.type == BOSS_MAGMA_GOLEM) ? 0x34 : 0x44;
        for (row = 0; row < 4; row++) {
            for (col = 0; col < 4; col++) {
                tile_idx = base_tile + (row * 4) + col;
                oam_spr(dungeon_boss.x + (col * 8), dungeon_boss.y + (row * 8), tile_idx, 3);
            }
        }
    }
}
