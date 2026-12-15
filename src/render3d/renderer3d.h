// 3D world rendering: spheres, orbit trails, labels and the starfield.
#ifndef SE2D_RENDERER3D_H
#define SE2D_RENDERER3D_H

#include <raylib.h>
#include "camera3d.h"
#include "../sim3d/types3d.h"

typedef struct {
    Model sphere;       // shared unit sphere mesh (radius 1)
    bool sphereReady;
} Renderer3D;

void renderer3d_init(Renderer3D *r);
void renderer3d_unload(Renderer3D *r);

// Draw the whole 3D scene inside BeginMode3D/EndMode3D.
void renderer3d_draw_scene(Renderer3D *r, View3D *cam, SimState3D *sim, Font label_font);

// Draw orbit trails only (call inside 3D mode).
void renderer3d_draw_orbits(View3D *cam, SimState3D *sim);

// Draw planet spheres only (call inside 3D mode).
void renderer3d_draw_bodies(Renderer3D *r, View3D *cam, SimState3D *sim);

// Draw body name labels as 2D text after EndMode3D.
void renderer3d_draw_labels(View3D *cam, SimState3D *sim, Font font);

#endif
