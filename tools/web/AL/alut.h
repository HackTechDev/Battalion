/* the functions of ALUT used by the game, which Emscripten lacks: see web.c */

#ifndef WEB_ALUT_H
#define WEB_ALUT_H

#include <AL/al.h>
#include <AL/alc.h>

void alutInit(int * argc, char ** argv);
void alutExit(void);
void alutLoadWAVFile(const char * path, ALenum * format, void ** data, ALsizei * size, ALsizei * freq, ALboolean * loop);
void alutUnloadWAV(ALenum format, void * data, ALsizei size, ALsizei freq);

/* the browser refuses any sound before the first key or click */
int soundReady(void);

#endif
