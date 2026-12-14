/* The file name of every effect and music track (sfx.h). */
#include "sfx.h"

const char *const sfx_files[SFX_COUNT] = {
    "",
#define SFX_NAME(id, file) file,
    SFX_LIST(SFX_NAME)
#undef SFX_NAME
};
const char *const music_files[MUS_COUNT] = {
    "",
#define MUS_NAME(id, file) file,
    MUSIC_LIST(MUS_NAME)
#undef MUS_NAME
};
