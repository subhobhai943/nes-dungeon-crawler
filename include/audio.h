#ifndef _AUDIO_H_
#define _AUDIO_H_

#define MUSIC_NONE     0
#define MUSIC_TITLE    1
#define MUSIC_DUNGEON  2
#define MUSIC_BOSS     3
#define MUSIC_VICTORY  4
#define MUSIC_GAMEOVER 5

void audio_init(void);
void music_play(unsigned char track);
void music_stop(void);
void audio_update_frame(void);

#endif // _AUDIO_H_
