#include <math.h>
#include <stdio.h>
#include <string.h>
#include "spawner3d.h"
#include "../core/constants.h"
#include "../sim3d/kepler3d.h"

// raymath gives us Vector3Add/Subtract/Scale/Length. Static inline, because
// camera3d.c already owns the out-of-line copy.
#define RAYMATH_STATIC_INLINE
#include "../raymath.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Presets from smallest to largest. Mass and radius are roughly Earth-like
// to stellar, so the tool covers planets, moons and stars.
static const SpawnPreset PRESETS[] = {
    {"Asteroid", 1.0e21, 2.0e5,  {140, 130, 120, 255}},
    {"Moon",     7.35e22, 1.737e6, {190, 190, 200, 255}},
    {"Planet",   5.972e24, 6.371e6, {70, 120, 190, 255}},
    {"Gas Giant",1.898e27, 6.9911e7, {200, 170, 110, 255}},
    {"Star",     1.989e30, 6.957e8, {255, 220, 120, 255}},
};
#define PRESET_COUNT ((int)(sizeof(PRESETS) / sizeof(PRESETS[0])))

// The velocity arrow is scaled so that a drag of one screen height means
// 20 km/s, which is a useful range for placing solar-system bodies.
#define DRAG_SPEED_PER_PIXEL 20000.0   // m/s per pixel

// How far the preview orbit is sampled, and how many points it may use.
#define PREVIEW_POINTS 256

void spawner_init(Spawner *s) {
    if (!s) return;
    memset(s, 0, sizeof(*s));
    s->mode = SPAWN_IDLE;
    s->preset = 2;   // start on "Planet"
}

void spawner_toggle(Spawner *s) {
    if (!s) return;
    if (s->mode == SPAWN_IDLE) {
        s->mode = SPAWN_PLACING;
        s->has_position = false;
    } else {
        s->mode = SPAWN_IDLE;
        s->has_position = false;
    }
}

void spawner_next_preset(Spawner *s) {
    if (!s) return;
    s->preset = (s->preset + 1) % PRESET_COUNT;
}

void spawner_prev_preset(Spawner *s) {
    if (!s) return;
    s->preset = (s->preset + PRESET_COUNT - 1) % PRESET_COUNT;
}

// The velocity for the aimed direction. A drag across the screen sets the
// speed and the direction in the plane of the ecliptic.
static Vec3d aimed_velocity(const View3D *view, Vec3d position, Vector2 mouse) {
    Vec3d plane;
    if (!camera3d_screen_to_plane(view, mouse, &plane)) return vec3d(0, 0, 0);

    Vec3d delta = vec3d_sub(plane, position);
    delta.z = 0.0;

    double len = vec3d_len(delta);
    if (len <= 0.0) return vec3d(0, 0, 0);

    // The drag length in pixels sets the speed; the direction is the drag.
    Vector2 origin;
    if (!camera3d_world_to_screen(view, position, &origin)) return vec3d(0, 0, 0);

    double dx = mouse.x - origin.x;
    double dy = mouse.y - origin.y;
    double pixels = sqrt(dx * dx + dy * dy);
    double speed = pixels * DRAG_SPEED_PER_PIXEL;

    return vec3d_scale(vec3d_scale(delta, 1.0 / len), speed);
}

int spawner_update(Spawner *s, View3D *view, SimState3D *sim) {
    if (!s || s->mode == SPAWN_IDLE) return -1;

    Vector2 mouse = GetMousePosition();

    // Right-click cancels, matching the camera's right-drag orbit.
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        s->mode = SPAWN_IDLE;
        s->has_position = false;
        return -1;
    }

    if (s->mode == SPAWN_PLACING) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            Vec3d point;
            if (camera3d_screen_to_plane(view, mouse, &point)) {
                s->position = point;
                s->has_position = true;
                s->mode = SPAWN_AIMING;
            }
        }
        return -1;
    }

    // Aiming: hold and drag to set the velocity, release to spawn.
    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        s->velocity = aimed_velocity(view, s->position, mouse);
        return -1;
    }

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        s->mode = SPAWN_IDLE;

        // A drag of almost nothing means no velocity was set; place the body
        // at rest so it simply falls toward the Sun.
        const SpawnPreset *p = &PRESETS[s->preset];
        int index = sim3d_add_body(sim, p->name, p->mass, p->radius,
                                   s->position, s->velocity, p->color);
        s->has_position = false;
        return index;
    }

    return -1;
}

void spawner_draw(Spawner *s, View3D *view, SimState3D *sim, Font font) {
    (void)font;
    if (!s || s->mode == SPAWN_IDLE || !s->has_position) return;

    Vector3 pos = camera3d_to_raylib(s->position);
    Vector3 vel = camera3d_to_raylib(s->velocity);

    BeginMode3D(view->cam);

    // The placement marker.
    DrawSphere(pos, 0.6f, (Color){120, 255, 120, 200});

    // The velocity arrow, scaled so it is visible at any zoom.
    double speed = vec3d_len(s->velocity);
    if (speed > 0.0) {
        // 1 km/s of velocity is drawn as a fixed fraction of the camera
        // distance, so the arrow stays readable when zoomed in or out.
        Vector3 offset = Vector3Subtract(view->cam.target, view->cam.position);
        float scale = Vector3Length(offset) * 0.25f / 30000.0f;
        Vector3 tip = Vector3Add(pos, Vector3Scale(vel, scale));
        DrawLine3D(pos, tip, (Color){255, 220, 80, 255});
        DrawSphere(tip, 0.4f, (Color){255, 220, 80, 255});
    }

    // The orbit the body would follow, sampled from its own state.
    if (speed > 0.0) {
        Body3D *sun = &sim->bodies[BODY_SUN];
        double mu = G * sun->mass;

        Vec3d rel_pos = vec3d_sub(s->position, sun->pos);
        Vec3d rel_vel = vec3d_sub(s->velocity, sun->velocity);

        static Vec3d buf[PREVIEW_POINTS];
        int n = kepler3d_sample_orbit(mu, rel_pos, rel_vel, 0.02, buf, PREVIEW_POINTS);
        for (int i = 0; i < n - 1; i++) {
            DrawLine3D(camera3d_to_raylib(buf[i]),
                       camera3d_to_raylib(buf[i + 1]),
                       (Color){120, 255, 120, 160});
        }
        if (n >= 2) {
            DrawLine3D(camera3d_to_raylib(buf[n - 1]),
                       camera3d_to_raylib(buf[0]),
                       (Color){120, 255, 120, 160});
        }
    }

    EndMode3D();
}

void spawner_draw_hud(Spawner *s, Font font) {
    if (!s || s->mode == SPAWN_IDLE) return;

    const SpawnPreset *p = &PRESETS[s->preset];

    DrawRectangleRounded((Rectangle){SCREEN_W - 380, 15, 365, 105}, 0.4f, 8.0f,
                         (Color){0, 0, 0, 190});

    char buf[160];
    const char *step = (s->mode == SPAWN_PLACING)
        ? "click to place the body"
        : "drag to aim, release to spawn";

    snprintf(buf, sizeof(buf), "SPAWN: %s", p->name);
    DrawTextEx(font, buf, (Vector2){SCREEN_W - 365, 25}, 22, 1, YELLOW);

    snprintf(buf, sizeof(buf), "%s", step);
    DrawTextEx(font, buf, (Vector2){SCREEN_W - 365, 55}, 16, 1, WHITE);

    snprintf(buf, sizeof(buf), "mass %.2e kg   radius %.2e m", p->mass, p->radius);
    DrawTextEx(font, buf, (Vector2){SCREEN_W - 365, 78}, 14, 1, GRAY);

    DrawTextEx(font, "1/2: preset   right-click: cancel",
               (Vector2){SCREEN_W - 365, 98}, 14, 1, GRAY);
}
