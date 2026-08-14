#ifndef _AUDIO_H_
#define _AUDIO_H_

#define MUSIC_NONE             0
#define MUSIC_TITLE            1
#define MUSIC_STORY_INTRO      2
#define MUSIC_FLOOR1_CRYPT     3
#define MUSIC_FLOOR2_MAGMA     4
#define MUSIC_FLOOR3_DRAGON    5
#define MUSIC_BOSS1_SKELETON   6
#define MUSIC_BOSS2_GOLEM      7
#define MUSIC_BOSS3_FINAL      8
#define MUSIC_FLOOR_CLEAR      9
#define MUSIC_VICTORY          10
#define MUSIC_GAMEOVER         11

void audio_init(void);
void music_play(unsigned char track);
void music_stop(void);
void audio_update_frame(void);

#endif // _AUDIO_H_
