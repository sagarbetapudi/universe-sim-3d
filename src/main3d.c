// Solar Explorer 3D — main loop. Option A: the 2D app (main.c) is untouched;
// this binary links the sim3d + render3d layers instead.
#include <math.h>
#include <stdio.h>
#include <time.h>

#include "core/constants.h"
#include "render3d/camera3d.h"
#include "render3d/renderer3d.h"
#include "render3d/spawner3d.h"
#include "sim3d/sim3d.h"
#include "assets/assets.h"

// Preset time-warp rates in seconds per second, from ten years per second
// backwards to a third of a second per second.
static const double WARP_LADDER[] = {
    -31536000, -1576800, -630720, -315360, -77760, -25920, -12096, -6048,
    -864, -432, -144, -72, -36, -18, -6, -3, -1.8,
    0.01, 1.8, 3, 6, 18, 36, 72, 144, 432, 864,
    6048, 12096, 25920, 77760, 315360, 630720, 1576800, 3153600
};
#define WARP_LADDER_LENGTH ((int)(sizeof(WARP_LADDER) / sizeof(WARP_LADDER[0])))

static double jump_rate(double rate, bool forward) {
    for (int i = 0; i < WARP_LADDER_LENGTH - 1; i++) {
        if (forward && rate >= WARP_LADDER[i] && rate < WARP_LADDER[i + 1]) {
            return WARP_LADDER[i + 1];
        }
        if (!forward && rate > WARP_LADDER[i] && rate <= WARP_LADDER[i + 1]) {
            return WARP_LADDER[i];
        }
    }
    if (forward) return WARP_LADDER[WARP_LADDER_LENGTH - 1];
    return WARP_LADDER[0];
}

#define SLIDER_X 600.0f
#define SLIDER_Y 830.0f
#define SLIDER_W 600.0f

// Options menu, toggled by the MENU button in the top-left corner.
// The panel is tall enough to enclose all three buttons (which end at
// y=310), and the selected-body HUD sits below the button so they do not
// overlap.
#define MENU_BUTTON_RECT ((Rectangle){15, 45, 43, 35})
#define MENU_PANEL_RECT ((Rectangle){0, 85, 260, 235})
#define MENU_GRID_RECT ((Rectangle){20, 140, 200, 50})
#define MENU_ORBITS_RECT ((Rectangle){20, 200, 200, 50})
#define MENU_PUSH_RECT ((Rectangle){20, 260, 200, 50})

static double adjust_rate_from_slider(double warp_rate, double slider_pos) {
    double rate = sim3d_slider_to_rate(fabs(slider_pos));
    return (slider_pos < 0.0) ? -rate : rate;
}

// A labelled toggle button. Returns true on click.
static bool menu_toggle(Rectangle rect, const char *label, bool on, Font font) {
    bool hovered = CheckCollisionPointRec(GetMousePosition(), rect);
    Color fill = on ? (Color){60, 90, 60, 255} : (Color){50, 50, 50, 255};
    if (hovered) {
        fill.r = (unsigned char)(fill.r * 1.4f);
        fill.g = (unsigned char)(fill.g * 1.4f);
        fill.b = (unsigned char)(fill.b * 1.4f);
    }

    DrawRectangleRounded(rect, 0.4f, 8.0f, fill);
    DrawRectangleRoundedLines(rect, 0.4f, 8.0f, (Color){120, 160, 120, 255});

    int width = (int)MeasureTextEx(font, label, 20.0f, 1.0f).x;
    DrawTextEx(font, label,
               (Vector2){rect.x + (rect.width - width) / 2.0f,
                         rect.y + (rect.height - 20.0f) / 2.0f},
               20.0f, 1.0f, WHITE);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// A labelled action button, disabled (and not clickable) when `enabled` is
// false. Returns true on click.
static bool menu_button(Rectangle rect, const char *label, bool enabled, Font font) {
    bool hovered = enabled && CheckCollisionPointRec(GetMousePosition(), rect);
    Color fill = enabled ? (Color){70, 60, 40, 255} : (Color){40, 40, 40, 255};
    Color border = enabled ? (Color){160, 140, 90, 255} : (Color){70, 70, 70, 255};
    if (hovered) {
        fill.r = (unsigned char)(fill.r * 1.4f);
        fill.g = (unsigned char)(fill.g * 1.4f);
        fill.b = (unsigned char)(fill.b * 1.4f);
    }

    DrawRectangleRounded(rect, 0.4f, 8.0f, fill);
    DrawRectangleRoundedLines(rect, 0.4f, 8.0f, border);

    int width = (int)MeasureTextEx(font, label, 20.0f, 1.0f).x;
    DrawTextEx(font, label,
               (Vector2){rect.x + (rect.width - width) / 2.0f,
                         rect.y + (rect.height - 20.0f) / 2.0f},
               20.0f, 1.0f, enabled ? WHITE : GRAY);

    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// Draws the options panel and applies any toggles. `open` is toggled by the
// MENU button, which is drawn by the caller.
static void draw_options_menu(SimState3D *sim, bool *open, int selected, Font font) {
    DrawRectangleRounded(MENU_BUTTON_RECT, 0.4f, 8.0f, (Color){40, 40, 40, 255});
    DrawRectangleRoundedLines(MENU_BUTTON_RECT, 0.4f, 8.0f, (Color){120, 160, 120, 255});
    DrawTextEx(font, "MENU", (Vector2){22, 52}, 16.0f, 1.0f, WHITE);

    if (!*open) return;

    DrawRectangleRounded(MENU_PANEL_RECT, 0.4f, 8.0f, (Color){0, 0, 0, 190});

    if (menu_toggle(MENU_GRID_RECT, "Grid", sim->showGrid, font)) {
        sim->showGrid = !sim->showGrid;
    }
    if (menu_toggle(MENU_ORBITS_RECT, "Orbit Trails", sim->showOrbits, font)) {
        sim->showOrbits = !sim->showOrbits;
    }

    // Big Push: send the selected planet out of the solar system by giving
    // it the escape velocity at its current distance from the Sun.
    bool can_push = (selected > BODY_SUN && selected < sim->bodyCount &&
                     sim->bodies[selected].active);
    if (menu_button(MENU_PUSH_RECT, "Big Push", can_push, font)) {
        sim3d_apply_escape_velocity(sim, selected);
    }
}

// True when the pointer sits on the warp slider, where the wheel adjusts the
// time rate instead of zooming the camera.
static bool over_warp_slider(void) {
    Vector2 mouse = GetMousePosition();
    return mouse.y >= SLIDER_Y - 20 && mouse.y <= SLIDER_Y + 20 &&
           mouse.x >= SLIDER_X && mouse.x <= SLIDER_X + SLIDER_W;
}

static void draw_warp_slider(SimState3D *sim, double *warp_rate, Font font, float wheel) {
    double magnitude = fabs(*warp_rate);
    double slider = sim3d_rate_to_slider(magnitude);
    if (*warp_rate < 0.0) slider = -slider;

    float knob_x = SLIDER_X + SLIDER_W / 2.0f + (float)(slider * SLIDER_W / 2.0f);

    DrawRectangle(SLIDER_X, SLIDER_Y, SLIDER_W, 6, DARKGRAY);
    DrawRectangle(SCREEN_HALF_X, SLIDER_Y, (knob_x - SCREEN_HALF_X), 6, BLUE);
    DrawCircleV((Vector2){knob_x, SLIDER_Y + 3}, 12, WHITE);
    DrawCircleV((Vector2){SCREEN_HALF_X, SLIDER_Y + 3}, 4, DARKGRAY);

    Vector2 mouse = GetMousePosition();

    // Click the knob to jump to a rate.
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
        CheckCollisionPointCircle(mouse, (Vector2){knob_x, SLIDER_Y + 3}, 18)) {
        double pos = (mouse.x - SCREEN_HALF_X) / (SLIDER_W / 2.0);
        if (pos < -1.0) pos = -1.0;
        if (pos > 1.0) pos = 1.0;
        *warp_rate = adjust_rate_from_slider(*warp_rate, pos);
        sim3d_set_rate(sim, *warp_rate);
    }

    // Scroll over the slider to fine-tune the rate. The wheel value is read
    // once per frame by the caller; raylib drains it on every read.
    if (wheel != 0.0f && over_warp_slider()) {
        double pos = slider + wheel * 0.05;
        if (pos < -1.0) pos = -1.0;
        if (pos > 1.0) pos = 1.0;
        *warp_rate = adjust_rate_from_slider(*warp_rate, pos);
        sim3d_set_rate(sim, *warp_rate);
    }

    char rate[64];
    if (!sim->running) {
        snprintf(rate, sizeof(rate), "PAUSED");
    } else if (fabs(*warp_rate) < 0.02) {
        snprintf(rate, sizeof(rate), "real time");
    } else {
        double yrs = *warp_rate / 31557600.0;
        if (fabs(yrs) >= 1.0) snprintf(rate, sizeof(rate), "%.2f yr/s", yrs);
        else if (fabs(*warp_rate) >= 86400.0) snprintf(rate, sizeof(rate), "%.0f day/s",
                                                       *warp_rate / 86400.0);
        else if (fabs(*warp_rate) >= 3600.0) snprintf(rate, sizeof(rate), "%.0f hr/s",
                                                       *warp_rate / 3600.0);
        else snprintf(rate, sizeof(rate), "%.0f s/s", *warp_rate);
    }
    DrawTextEx(font, rate, (Vector2){815, 780}, 26, 1, WHITE);
}

int main(void) {
    SetTraceLogLevel(LOG_WARNING);
    InitWindow(SCREEN_W, SCREEN_H, "Solar Explorer 3D");
    SetTargetFPS(TARGET_FPS);
    // X releases a followed body, so it must NOT also be the exit key:
    // raylib would close the window before the release could happen.
    // 0 disables the exit key; ESC quits instead.
    SetExitKey(KEY_ESCAPE);

    Assets assets;
    assets_load(&assets);

    SimState3D sim;
    sim3d_init(&sim);
    sim3d_set_rate(&sim, 86400.0); // 1 day per second to start

    View3D view;
    camera3d_init(&view);

    Renderer3D renderer;
    renderer3d_init(&renderer);

    // Attach loaded textures to the bodies.
    for (int i = 0; i < BODY_COUNT; i++) {
        sim.bodies[i].texture = assets.planet[i];
    }

    double warp_rate = 86400.0;
    int selected = -1;
    bool dragging = false;
    bool options_open = false;

    Spawner spawner;
    spawner_init(&spawner);

    while (!WindowShouldClose()) {
        // ---- Input ----
        if (IsKeyPressed(KEY_SPACE)) sim.running = !sim.running;

        if (IsKeyPressed(KEY_R)) {
            sim3d_reset(&sim);
            camera3d_init(&view);
            warp_rate = 86400.0;
            sim3d_set_rate(&sim, warp_rate);
            selected = -1;
            for (int i = 0; i < BODY_COUNT; i++) {
                sim.bodies[i].texture = assets.planet[i];
            }
        }

        if (IsKeyPressed(KEY_RIGHT)) {
            warp_rate = jump_rate(warp_rate, true);
            sim3d_set_rate(&sim, warp_rate);
        }
        if (IsKeyPressed(KEY_LEFT)) {
            warp_rate = jump_rate(warp_rate, false);
            sim3d_set_rate(&sim, warp_rate);
        }

        // Key G toggles the grid, M opens the options menu.
        if (IsKeyPressed(KEY_G)) sim.showGrid = !sim.showGrid;
        if (IsKeyPressed(KEY_M)) options_open = !options_open;

        // B opens the spawner, 1/2 pick the body preset.
        if (IsKeyPressed(KEY_B)) spawner_toggle(&spawner);
        if (IsKeyPressed(KEY_ONE)) spawner.preset = 0;
        if (IsKeyPressed(KEY_TWO)) spawner.preset = 1;
        if (IsKeyPressed(KEY_THREE)) spawner.preset = 2;
        if (IsKeyPressed(KEY_FOUR)) spawner.preset = 3;
        if (IsKeyPressed(KEY_FIVE)) spawner.preset = 4;

        // The wheel is read exactly once per frame: raylib drains the
        // accumulated scroll on each read, so a second read returns 0.
        float wheel = GetMouseWheelMove();
        if (wheel != 0.0f && !over_warp_slider()) {
            if (wheel > 0.0f) camera3d_zoom(&view, 0.85);
            else camera3d_zoom(&view, 1.0 / 0.85);
        }

        // WASD flies the camera: W/S along the view direction, A/D sideways.
        {
            float fwd = 0.0f, strafe = 0.0f;
            if (IsKeyDown(KEY_W)) fwd += 1.0f;
            if (IsKeyDown(KEY_S)) fwd -= 1.0f;
            if (IsKeyDown(KEY_D)) strafe += 1.0f;
            if (IsKeyDown(KEY_A)) strafe -= 1.0f;
            if (fwd != 0.0f || strafe != 0.0f) {
                camera3d_move(&view, fwd, strafe, GetFrameTime());
            }
        }

        // The spawner takes the mouse while it is active.
        int spawned = spawner_update(&spawner, &view, &sim);
        if (spawned >= 0) {
            selected = spawned;
            camera3d_follow(&view, spawned);
        }

        // Click a body to select it: ray-sphere picking.
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && spawner.mode == SPAWN_IDLE) {
            Vector2 mouse = GetMousePosition();
            bool on_menu = CheckCollisionPointRec(mouse, MENU_BUTTON_RECT) ||
                           (options_open && CheckCollisionPointRec(mouse, MENU_PANEL_RECT));

            if (CheckCollisionPointRec(mouse, MENU_BUTTON_RECT)) {
                options_open = !options_open;
            } else if (!on_menu) {
                Ray ray = GetScreenToWorldRay(mouse, view.cam);
                selected = -1;
                double best = 1e30;
                for (int i = 0; i < sim.bodyCount; i++) {
                    Body3D *b = &sim.bodies[i];
                    if (!b->active) continue;
                    double world_r = (b->radius > sim.minRadius * 1e9) ? b->radius : sim.minRadius * 1e9;
                    Vector3 centre = camera3d_to_raylib(b->pos);
                    RayCollision hit = GetRayCollisionSphere(ray, centre, (float)(world_r * CAMERA3D_WORLD_SCALE));
                    if (hit.hit && hit.distance < best) {
                        best = hit.distance;
                        selected = i;
                    }
                }
                if (selected >= 0) {
                    camera3d_follow(&view, selected);
                }
            }
        }

        // Right-drag orbits, middle-drag pans.
        if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) dragging = true;
        if (dragging && IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
            camera3d_orbit(&view, GetMouseDelta());
        } else if (IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) {
            dragging = false;
        }

        if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
            camera3d_pan(&view, GetMouseDelta());
        }

        // X deselects.
        if (IsKeyPressed(KEY_X) && selected >= 0) {
            selected = -1;
            camera3d_stop(&view);
        }

        // ---- Sim ----
        if (sim.running) sim3d_step(&sim, GetFrameTime());
        camera3d_update(&view, &sim);

        // ---- Draw ----
        BeginDrawing();
        ClearBackground(BLACK);

        renderer3d_draw_scene(&renderer, &view, &sim, assets.mono);
        spawner_draw(&spawner, &view, &sim, assets.mono);

        // HUD: time and selected body.
        char timebuf[128];
        double years = sim.elapsed / 31557600.0;
        snprintf(timebuf, sizeof(timebuf), "T+ %.3f yr   FPS %d", years, GetFPS());
        DrawTextEx(assets.mono, timebuf, (Vector2){15, 15}, 20, 1, RAYWHITE);

        if (selected >= 0) {
            // Below the MENU button, which occupies y 45..80.
            DrawTextEx(assets.mono, sim.bodies[selected].name,
                       (Vector2){15, 92}, 28, 1, YELLOW);
            DrawTextEx(assets.mono, "X to release", (Vector2){15, 128}, 16, 1, GRAY);
        }

        draw_warp_slider(&sim, &warp_rate, assets.mono, wheel);

        draw_options_menu(&sim, &options_open, selected, assets.mono);
        spawner_draw_hud(&spawner, assets.mono);

        DrawTextEx(assets.mono,
                   "wheel: zoom  WASD: fly  right-drag: orbit  middle-drag: pan  G: grid  M: menu  B: spawn",
                   (Vector2){520, 870}, 16, 1, GRAY);

        EndDrawing();
    }

    sim3d_free_orbits(&sim);
    renderer3d_unload(&renderer);
    assets_unload(&assets);
    CloseWindow();
    return 0;
}
