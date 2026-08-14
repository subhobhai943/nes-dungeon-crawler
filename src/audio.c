#include "../include/neslib.h"
#include "../include/audio.h"

// APU Register definitions for direct audio control
#define APU_P1_CTRL  *((volatile unsigned char*)0x4000)
#define APU_P1_RAMP  *((volatile unsigned char*)0x4001)
#define APU_P1_FT    *((volatile unsigned char*)0x4002)
#define APU_P1_CT    *((volatile unsigned char*)0x4003)

#define APU_P2_CTRL  *((volatile unsigned char*)0x4004)
#define APU_P2_RAMP  *((volatile unsigned char*)0x4005)
#define APU_P2_FT    *((volatile unsigned char*)0x4006)
#define APU_P2_CT    *((volatile unsigned char*)0x4007)

#define APU_TR_CTRL  *((volatile unsigned char*)0x4008)
#define APU_TR_FT    *((volatile unsigned char*)0x400A)
#define APU_TR_CT    *((volatile unsigned char*)0x400B)

#define APU_NO_CTRL  *((volatile unsigned char*)0x400C)
#define APU_NO_FREQ  *((volatile unsigned char*)0x400E)
#define APU_NO_LEN   *((volatile unsigned char*)0x400F)

static unsigned char current_track = MUSIC_NONE;
static unsigned char music_step_idx = 0;
static unsigned char music_tick = 0;

// Note frequency lookup table (16-bit timer values for NTSC NES)
// Index: 0=Rest, 1=C3, 2=D3, 3=E3, 4=F3, 5=G3, 6=A3, 7=B3, 8=C4, 9=D4, 10=E4, 11=F4, 12=G4, 13=A4, 14=B4, 15=C5
static const unsigned int NOTE_FREQ[16] = {
    0,      // 0: Rest
    0x0356, // 1: C3 (130.8 Hz)
    0x02F9, // 2: D3 (146.8 Hz)
    0x02A6, // 3: E3 (164.8 Hz)
    0x0280, // 4: F3 (174.6 Hz)
    0x023C, // 5: G3 (196.0 Hz)
    0x01FA, // 6: A3 (220.0 Hz)
    0x01C0, // 7: B3 (246.9 Hz)
    0x01AB, // 8: C4 (261.6 Hz)
    0x017C, // 9: D4 (293.7 Hz)
    0x0153, // 10: E4 (329.6 Hz)
    0x0140, // 11: F4 (349.2 Hz)
    0x011E, // 12: G4 (392.0 Hz)
    0x00FD, // 13: A4 (440.0 Hz)
    0x00E1, // 14: B4 (493.9 Hz)
    0x00D5  // 15: C5 (523.3 Hz)
};

// Track 1: Title Screen Theme (Heroic & mysterious arpeggios)
static const unsigned char MUSIC_TITLE_NOTES[32] = {
    1, 5, 8, 12, 10, 8, 5, 3,
    2, 6, 9, 13, 12, 9, 6, 4,
    1, 5, 8, 12, 13, 12, 10, 8,
    5, 8, 12, 15, 12, 10, 8, 5
};

// Track 2: Dungeon Crawl Theme (Driving, dark rhythmic beat)
static const unsigned char MUSIC_DUNGEON_NOTES[32] = {
    1, 1, 4, 5,  1, 1, 6, 5,
    1, 1, 4, 5,  8, 6, 5, 4,
    2, 2, 5, 6,  2, 2, 7, 6,
    1, 5, 8, 10, 8, 5, 4, 3
};

// Track 3: Boss Battle Theme (Urgent, fast tempo pulse)
static const unsigned char MUSIC_BOSS_NOTES[16] = {
    15, 12, 10, 12, 15, 12, 10, 8,
    13, 10, 8, 10,  13, 10, 8, 5
};

// Track 4: Victory Fanfare (Triumphant brass)
static const unsigned char MUSIC_VICTORY_NOTES[16] = {
    8, 8, 8, 12, 10, 12, 15, 0,
    12, 15, 15, 15, 15, 0, 0, 0
};

// Track 5: Game Over (Descent)
static const unsigned char MUSIC_GAMEOVER_NOTES[16] = {
    10, 9, 8, 6,  5, 4, 3, 1,
    0, 0, 0, 0,   0, 0, 0, 0
};

void audio_init(void) {
    apu_init();
    current_track = MUSIC_NONE;
    music_step_idx = 0;
    music_tick = 0;
}

void music_play(unsigned char track) {
    if (current_track == track) return;
    current_track = track;
    music_step_idx = 0;
    music_tick = 0;
}

void music_stop(void) {
    current_track = MUSIC_NONE;
    APU_P1_CTRL = 0x30;
    APU_P2_CTRL = 0x30;
    APU_TR_CTRL = 0x80;
}

void audio_update_frame(void) {
    unsigned char note = 0;
    unsigned int freq = 0;
    unsigned char speed = 8; // ticks per note

    if (current_track == MUSIC_NONE) return;

    if (current_track == MUSIC_BOSS) {
        speed = 5; // Fast boss tempo
    } else if (current_track == MUSIC_VICTORY) {
        speed = 10;
    } else if (current_track == MUSIC_GAMEOVER) {
        speed = 14;
    }

    music_tick++;
    if (music_tick < speed) return;
    music_tick = 0;

    // Fetch note for current track
    if (current_track == MUSIC_TITLE) {
        note = MUSIC_TITLE_NOTES[music_step_idx & 31];
        music_step_idx++;
        if (music_step_idx >= 32) music_step_idx = 0;
    } else if (current_track == MUSIC_DUNGEON) {
        note = MUSIC_DUNGEON_NOTES[music_step_idx & 31];
        music_step_idx++;
        if (music_step_idx >= 32) music_step_idx = 0;
    } else if (current_track == MUSIC_BOSS) {
        note = MUSIC_BOSS_NOTES[music_step_idx & 15];
        music_step_idx++;
        if (music_step_idx >= 16) music_step_idx = 0;
    } else if (current_track == MUSIC_VICTORY) {
        note = MUSIC_VICTORY_NOTES[music_step_idx & 15];
        if (music_step_idx < 15) music_step_idx++;
    } else if (current_track == MUSIC_GAMEOVER) {
        note = MUSIC_GAMEOVER_NOTES[music_step_idx & 15];
        if (music_step_idx < 15) music_step_idx++;
    }

    if (note == 0) {
        // Rest
        APU_P1_CTRL = 0x30;
        APU_TR_CTRL = 0x80;
    } else {
        freq = NOTE_FREQ[note & 15];
        
        // Pulse 1 melody
        APU_P1_CTRL = 0x8A; // 50% duty, volume 10
        APU_P1_FT   = (unsigned char)(freq & 0xFF);
        APU_P1_CT   = (unsigned char)((freq >> 8) & 0x07) | 0x08;

        // Triangle bass harmony (one octave lower)
        if (freq > 0) {
            unsigned int tri_freq = freq << 1;
            if (tri_freq < 0x07FF) {
                APU_TR_CTRL = 0xFF; // Linear counter max
                APU_TR_FT   = (unsigned char)(tri_freq & 0xFF);
                APU_TR_CT   = (unsigned char)((tri_freq >> 8) & 0x07) | 0x08;
            }
        }
    }
}
