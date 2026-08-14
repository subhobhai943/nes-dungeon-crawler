#ifndef _NESLIB_H_
#define _NESLIB_H_

// Gamepad button bitmasks
#define PAD_A       0x80
#define PAD_B       0x40
#define PAD_SELECT  0x20
#define PAD_START   0x10
#define PAD_UP      0x08
#define PAD_DOWN    0x04
#define PAD_LEFT    0x02
#define PAD_RIGHT   0x01

// Nametable memory helpers
#define NTADR_A(x, y) (0x2000 | ((y) << 5) | (x))
#define NTADR_B(x, y) (0x2400 | ((y) << 5) | (x))
#define NTADR_C(x, y) (0x2800 | ((y) << 5) | (x))
#define NTADR_D(x, y) (0x2C00 | ((y) << 5) | (x))

// Sprite flipping attributes
#define OAM_FLIP_H  0x40
#define OAM_FLIP_V  0x80
#define OAM_BEHIND  0x20

// Sound FX IDs
#define SFX_SWORD_SLASH  1
#define SFX_ENEMY_HIT    2
#define SFX_HERO_HURT    3
#define SFX_COIN         4
#define SFX_KEY_CHEST    5
#define SFX_DOOR_UNLOCK  6
#define SFX_BOSS_ROAR    7
#define SFX_FIREBALL     8

// PPU & Hardware Control
void __fastcall__ ppu_off(void);
void __fastcall__ ppu_on_all(void);
void __fastcall__ ppu_wait_nmi(void);
void __fastcall__ scroll(unsigned char x, unsigned char y);

// VRAM Access
void __fastcall__ vram_adr(unsigned int adr);
void __fastcall__ vram_put(unsigned char val);
void __fastcall__ vram_fill(unsigned char val, unsigned int count);
void __fastcall__ vram_write(const unsigned char *src, unsigned int size);

// Palette Control
void __fastcall__ pal_bg(const unsigned char *data);
void __fastcall__ pal_spr(const unsigned char *data);
void __fastcall__ pal_col(unsigned char idx, unsigned char color);
void __fastcall__ pal_clear(void);

// Sprites & OAM
void __fastcall__ oam_clear(void);
void __fastcall__ oam_spr(unsigned char x, unsigned char y, unsigned char chr, unsigned char attr);
void __fastcall__ oam_meta_spr(unsigned char x, unsigned char y, const unsigned char *metaspr);

// Controllers
unsigned char __fastcall__ pad_poll(unsigned char pad);
unsigned char __fastcall__ pad_state_get(unsigned char pad);
#define pad_state(pad) pad_state_get(pad)
unsigned char __fastcall__ pad_trigger(unsigned char pad);

// APU Sound & Music
void __fastcall__ apu_init(void);
void __fastcall__ sfx_play(unsigned char sfx_id, unsigned char channel);

#endif // _NESLIB_H_
