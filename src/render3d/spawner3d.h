// Spawner tool: place a new body on the ecliptic plane and aim its
// velocity with a live Keplerian orbit preview.
#ifndef SE2D_SPAWNER3D_H
#define SE2D_SPAWNER3D_H

#include <raylib.h>
#include "camera3d.h"
#include "../sim3d/sim3d.h"
#include "../sim3d/types3d.h"

// The four body presets the user can cycle through.
typedef struct {
    const char *name;
    double mass;     // kg
    double radius;   // m
    Color color;
} SpawnPreset;

typedef enum {
    SPAWN_IDLE = 0,      // not in spawn mode
    SPAWN_PLACING,       // waiting for the click that sets the position
    SPAWN_AIMING,        // dragging to set the velocity
} SpawnMode;

typedef struct {
    SpawnMode mode;
    int preset;          // index into the preset table
    Vec3d position;      // where the body will go, metres
    Vec3d velocity;      // the velocity being aimed, m/s
    bool has_position;
} Spawner;

void spawner_init(Spawner *s);

// Toggle spawn mode on and off.
void spawner_toggle(Spawner *s);

// Cycle through the body presets.
void spawner_next_preset(Spawner *s);
void spawner_prev_preset(Spawner *s);

// Handle the mouse for the current frame. Returns the index of the new body
// when one was spawned, or -1.
int spawner_update(Spawner *s, View3D *view, SimState3D *sim);

// Draw the preview: the placement marker, the velocity arrow and the orbit
// the body would follow.
void spawner_draw(Spawner *s, View3D *view, SimState3D *sim, Font font);

// Draw the on-screen instructions while in spawn mode.
void spawner_draw_hud(Spawner *s, Font font);

#endif
