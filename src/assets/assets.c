#include "assets.h"
#include <stdio.h>

static const char *planetPaths[BODY_TYPE_COUNT] = {
    "assets/planets/sun.png",
    "assets/planets/mercury.png",
    "assets/planets/venus.png",
    "assets/planets/earth.png",
    "assets/planets/mars.png",
    "assets/planets/jupiter.png",
    "assets/planets/saturn.png",
    "assets/planets/uranus.png",
    "assets/planets/neptune.png",
    "assets/planets/pluto.png",
};

static Texture2D load_texture(const char *path) {
    Texture2D tex = LoadTexture(path);
    if (tex.id == 0) {
        fprintf(stderr, "warning: failed to load texture %s\n", path);
    }
    return tex;
}

void assets_load(Assets *assets) {
    for (int i = 0; i < BODY_TYPE_COUNT; i++) {
        assets->planet[i] = load_texture(planetPaths[i]);
    }

    assets->calendar = load_texture("assets/ui/calendar.png");
    assets->pause = load_texture("assets/ui/pause.png");
    assets->raptor = load_texture("assets/ui/raptor.png");
    assets->solarSystem = load_texture("assets/ui/solarSystem.png");

    assets->mono = LoadFont("assets/font/Monocraft.ttf");
    assets->serif = LoadFont("assets/font/times.ttf");

    if (assets->mono.glyphCount == 0 || assets->mono.baseSize == 0) {
        fprintf(stderr, "warning: failed to load Monocraft font, using default\n");
        assets->mono = GetFontDefault();
    }
    if (assets->serif.glyphCount == 0 || assets->serif.baseSize == 0) {
        fprintf(stderr, "warning: failed to load Times font, using default\n");
        assets->serif = GetFontDefault();
    }
}

void assets_unload(Assets *assets) {
    for (int i = 0; i < BODY_TYPE_COUNT; i++) {
        if (assets->planet[i].id != 0) UnloadTexture(assets->planet[i]);
    }
    if (assets->calendar.id != 0) UnloadTexture(assets->calendar);
    if (assets->pause.id != 0) UnloadTexture(assets->pause);
    if (assets->raptor.id != 0) UnloadTexture(assets->raptor);
    if (assets->solarSystem.id != 0) UnloadTexture(assets->solarSystem);
    if (assets->mono.glyphCount != 0) UnloadFont(assets->mono);
    if (assets->serif.glyphCount != 0) UnloadFont(assets->serif);
}
