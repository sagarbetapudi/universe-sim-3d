// Texture and font loading.
#ifndef SE2D_ASSETS_H
#define SE2D_ASSETS_H

#include "../core/types.h"

typedef struct {
    Texture2D planet[BODY_TYPE_COUNT];
    Texture2D calendar;
    Texture2D pause;
    Texture2D raptor;
    Texture2D solarSystem;
    Font mono;   // Monocraft, for HUD and labels
    Font serif;  // Times, for headings and data tables
} Assets;

void assets_load(Assets *assets);
void assets_unload(Assets *assets);

#endif
