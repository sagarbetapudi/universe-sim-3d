#include <math.h>
#include <stdlib.h>
#include "renderer3d.h"
#include "../core/constants.h"

#ifndef DEG2RAD_F
#define DEG2RAD_F (3.14159265358979323846f / 180.0f)
#endif

void renderer3d_init(Renderer3D *r) {
    r->sphere = LoadModelFromMesh(GenMeshSphere(1.0f, 24, 16));
    r->sphereReady = true;
}

void renderer3d_unload(Renderer3D *r) {
    if (r->sphereReady) {
        UnloadModel(r->sphere);
        r->sphereReady = false;
    }
}

void renderer3d_draw_orbits(View3D *cam, SimState3D *sim) {
    (void)cam;
    if (!sim->showOrbits) return;

    for (int i = BODY_MERCURY; i < sim->bodyCount; i++) {
        Vec3d *pts = sim->orbitPoints[i];
        int n = sim->orbitPointCount[i];
        if (!pts || n < 2) continue;

        Body3D *b = &sim->bodies[i];
        Color c = b->color;
        c.a = 90; // faint trails

        for (int j = 0; j < n - 1; j++) {
            Vector3 a = camera3d_to_raylib(pts[j]);
            Vector3 bpos = camera3d_to_raylib(pts[j + 1]);
            DrawLine3D(a, bpos, c);
        }
        // Close the loop.
        Vector3 first = camera3d_to_raylib(pts[0]);
        Vector3 last = camera3d_to_raylib(pts[n - 1]);
        DrawLine3D(last, first, c);
    }
}

void renderer3d_draw_bodies(Renderer3D *r, View3D *cam, SimState3D *sim) {
    for (int i = 0; i < sim->bodyCount; i++) {
        Body3D *b = &sim->bodies[i];
        if (!b->active) continue;

        // World radius, but enforce a minimum so small planets stay visible.
        double world_r = b->radius;
        double min_r = sim->minRadius * 1.0e9; // minRadius px ≈ minRadius * 1e9 m at dist scale
        if (world_r < min_r) world_r = min_r;
        if (world_r <= 0.0) world_r = 1.0e6;

        float scale = (float)(world_r * CAMERA3D_WORLD_SCALE);
        Vector3 pos = camera3d_to_raylib(b->pos);

        // Self-rotation around the body's tilted axis.
        float rot_deg = 0.0f;
        if (sim->planetRotation && b->rotationPeriod != 0.0) {
            rot_deg = (float)fmod(sim->elapsed / b->rotationPeriod * 360.0 + 90.0, 360.0);
        }

        // Use the planet texture as the diffuse map if loaded.
        if (b->texture.id != 0 && r->sphereReady) {
            SetMaterialTexture(&r->sphere.materials[0], MATERIAL_MAP_DIFFUSE, b->texture);
            DrawModelEx(r->sphere, pos, (Vector3){0, 1, 0}, rot_deg,
                        (Vector3){scale, scale, scale}, RAYWHITE);
        } else if (r->sphereReady) {
            DrawModelEx(r->sphere, pos, (Vector3){0, 1, 0}, rot_deg,
                        (Vector3){scale, scale, scale}, b->color);
        } else {
            DrawSphere(pos, scale, b->color);
        }

        // Remember the on-screen radius for labels and picking. Use the
        // same clamped radius the sphere was drawn with, otherwise the label
        // offset does not match the visible model.
        b->drawPos = pos;
        b->drawRadius = (float)camera3d_body_radius_px(cam, world_r);
    }
}

void renderer3d_draw_labels(View3D *cam, SimState3D *sim, Font font) {
    for (int i = 0; i < sim->bodyCount; i++) {
        Body3D *b = &sim->bodies[i];
        if (!b->active) continue;
        // Only label bodies too small to read a texture on.
        if (b->drawRadius > 25.0f) continue;

        Vector2 screen;
        if (!camera3d_world_to_screen(cam, b->pos, &screen)) continue;
        if (screen.x < 0 || screen.x > SCREEN_W || screen.y < 0 || screen.y > SCREEN_H) continue;

        int width = (int)MeasureTextEx(font, b->name, 15.0f, 1.0f).x;
        DrawTextEx(font, b->name,
                   (Vector2){screen.x - width / 2.0f + b->drawRadius + 4,
                             screen.y - 8.0f},
                   15.0f, 1.0f, RAYWHITE);
    }
}

void renderer3d_draw_scene(Renderer3D *r, View3D *cam, SimState3D *sim, Font label_font) {
    BeginMode3D(cam->cam);

    // Faint reference grid on the ecliptic plane. Neptune's orbit reaches
    // ~4500 scene units, so span ±6000; 120 lines 100 units apart keeps the
    // whole system inside the grid without the earlier 1200-line density.
    if (sim->showGrid) DrawGrid(120, 100.0f);

    renderer3d_draw_orbits(cam, sim);
    renderer3d_draw_bodies(r, cam, sim);

    EndMode3D();

    renderer3d_draw_labels(cam, sim, label_font);
}
