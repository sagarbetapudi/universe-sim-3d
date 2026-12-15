#include <math.h>
#include "camera3d.h"
#include "../core/constants.h"

// raymath.h is vendored next to raylib.h in this folder.
// (raylib.h is also local).
#define RAYMATH_IMPLEMENTATION
#include "../raymath.h"

#ifndef DEG2RAD_F
#define DEG2RAD_F (3.14159265358979323846f / 180.0f)
#endif

#define FOLLOW_TARGET_RADIUS 200.0   // px the target should appear at
#define FOLLOW_ZOOM_STEP 0.95
#define ORBIT_SPEED 0.005           // radians per pixel
#define MOVE_SPEED_FRACTION 0.6     // fraction of the view span per second
#define DIST_MIN 1.0e6              // metres, closest dolly
#define DIST_MAX 1.0e13             // metres, ~67000 AU

// World scale: metres are huge, so the 3D scene works in units of 1e9 m
// (roughly millions of km). This keeps float precision usable.
#define WORLD_SCALE 1.0e-9

static Vector3 to_raylib(Vec3d v) {
    return (Vector3){(float)(v.x * WORLD_SCALE), (float)(v.z * WORLD_SCALE), (float)(v.y * WORLD_SCALE)};
}

static Vec3d from_raylib(Vector3 v) {
    return vec3d(v.x / WORLD_SCALE, v.z / WORLD_SCALE, v.y / WORLD_SCALE);
}

void camera3d_init(View3D *v) {
    v->cam.position = (Vector3){0.0f, 100.0f, -200.0f};
    v->cam.target = (Vector3){0.0f, 0.0f, 0.0f};
    v->cam.up = (Vector3){0.0f, 1.0f, 0.0f};
    v->cam.fovy = 60.0f;
    v->cam.projection = CAMERA_PERSPECTIVE;
    v->mode = VIEW3D_FREE;
    v->target = -1;
    v->moving = false;
}

static Vector3 forward(const View3D *v) {
    Vector3 f = Vector3Subtract(v->cam.target, v->cam.position);
    return Vector3Normalize(f);
}

static Vector3 right(const View3D *v) {
    Vector3 f = forward(v);
    Vector3 r = Vector3CrossProduct(f, v->cam.up);
    return Vector3Normalize(r);
}

void camera3d_orbit(View3D *v, Vector2 mouse_delta) {
    // Yaw around the world up axis, pitch around the camera right axis.
    Vector3 f = forward(v);
    Vector3 r = right(v);

    float yaw = -mouse_delta.x * ORBIT_SPEED;
    float pitch = -mouse_delta.y * ORBIT_SPEED;

    // Rotate the offset vector (target - position) by yaw around Y, then pitch around r.
    Vector3 offset = Vector3Subtract(v->cam.target, v->cam.position);
    offset = Vector3RotateByAxisAngle(offset, (Vector3){0, 1, 0}, yaw);
    offset = Vector3RotateByAxisAngle(offset, r, pitch);

    // Clamp pitch so the camera never flips past the poles.
    float len = Vector3Length(offset);
    float new_y = offset.y / len;
    if (new_y > 0.999f) new_y = 0.999f;
    if (new_y < -0.999f) new_y = -0.999f;
    float horiz = sqrtf(1.0f - new_y * new_y);
    Vector3 dir = Vector3Normalize(offset);
    dir.y = new_y;
    float xy = Vector3Length((Vector3){dir.x, 0, dir.z});
    if (xy > 0.0f) {
        dir.x = dir.x / xy * horiz;
        dir.z = dir.z / xy * horiz;
    }

    v->cam.target = Vector3Add(v->cam.position, Vector3Scale(dir, len));
    (void)f;
}

void camera3d_zoom(View3D *v, double factor) {
    Vector3 offset = Vector3Subtract(v->cam.target, v->cam.position);
    double len = Vector3Length(offset);
    double next = len * factor;
    if (next < DIST_MIN * WORLD_SCALE) next = DIST_MIN * WORLD_SCALE;
    if (next > DIST_MAX * WORLD_SCALE) next = DIST_MAX * WORLD_SCALE;
    Vector3 dir = Vector3Normalize(offset);
    // Dolly the camera along the view axis and leave the target alone.
    // Sliding the target instead would keep the view matrix identical, so
    // nothing on screen would actually grow or shrink.
    v->cam.position = Vector3Subtract(v->cam.target, Vector3Scale(dir, (float)next));
}

void camera3d_pan(View3D *v, Vector2 mouse_delta) {
    // Move the target in the camera's screen plane. Scale by distance so the
    // pan speed feels constant at any zoom.
    Vector3 offset = Vector3Subtract(v->cam.target, v->cam.position);
    double len = Vector3Length(offset);
    Vector3 r = right(v);
    Vector3 up = Vector3CrossProduct(r, forward(v));

    // Pixels to world units at the target depth.
    double world_per_px = 2.0 * len * tan(v->cam.fovy * DEG2RAD_F / 2.0) / SCREEN_H;
    Vector3 shift = Vector3Add(
        Vector3Scale(r, (float)(-mouse_delta.x * world_per_px)),
        Vector3Scale(up, (float)(mouse_delta.y * world_per_px)));
    v->cam.target = Vector3Add(v->cam.target, shift);
    v->cam.position = Vector3Add(v->cam.position, shift);
}

void camera3d_move(View3D *v, float forward, float right, float dt) {
    if (forward == 0.0f && right == 0.0f) return;

    // Moving the camera cancels an in-flight follow transition.
    if (v->moving) {
        v->moving = false;
        v->mode = VIEW3D_FREE;
        v->target = -1;
    }

    Vector3 offset = Vector3Subtract(v->cam.target, v->cam.position);
    double len = Vector3Length(offset);

    // Fly speed is proportional to the viewing distance, so a step covers a
    // constant fraction of the visible span at any zoom level.
    double speed = len * MOVE_SPEED_FRACTION * dt;
    if (speed <= 0.0) return;

    Vector3 f = Vector3Normalize(offset);
    Vector3 r = Vector3Normalize(Vector3CrossProduct(f, v->cam.up));

    Vector3 shift = Vector3Add(Vector3Scale(f, (float)(forward * speed)),
                               Vector3Scale(r, (float)(right * speed)));
    v->cam.position = Vector3Add(v->cam.position, shift);
    v->cam.target = Vector3Add(v->cam.target, shift);
}

void camera3d_follow(View3D *v, int body_index) {
    v->target = body_index;
    v->moving = true;
    v->mode = (body_index < 0) ? VIEW3D_ZOOM_OUT : VIEW3D_FOLLOW;
}

void camera3d_stop(View3D *v) {
    v->mode = VIEW3D_FREE;
    v->target = -1;
    v->moving = false;
}

static void centre_on(View3D *v, Vec3d world) {
    Vector3 t = to_raylib(world);
    Vector3 offset = Vector3Subtract(v->cam.target, v->cam.position);
    v->cam.position = Vector3Add(t, offset);
    v->cam.target = t;
}

double camera3d_body_radius_px(const View3D *v, double world_radius) {
    Vector3 offset = Vector3Subtract(v->cam.target, v->cam.position);
    double dist = Vector3Length(offset) / WORLD_SCALE; // back to metres
    if (dist <= 0.0) return 0.0;
    // Perspective projection: px = world_radius / dist * (SCREEN_H/2) / tan(fovy/2)
    double px = (world_radius / dist) * (SCREEN_H / 2.0) / tan(v->cam.fovy * DEG2RAD_F / 2.0);
    return px;
}

void camera3d_update(View3D *v, SimState3D *sim) {
    if (!v->moving) return;

    if (v->mode == VIEW3D_FOLLOW && v->target >= 0 && v->target < sim->bodyCount &&
        sim->bodies[v->target].active) {
        Body3D *b = &sim->bodies[v->target];
        double world_r = (b->radius > 0.0) ? b->radius : 1.0;

        // Always keep the target centred.
        centre_on(v, b->pos);

        // Zoom in until the body appears at FOLLOW_TARGET_RADIUS px.
        double px = camera3d_body_radius_px(v, world_r);
        if (px < FOLLOW_TARGET_RADIUS) {
            camera3d_zoom(v, FOLLOW_ZOOM_STEP);
        } else {
            v->moving = false;
        }
    } else if (v->mode == VIEW3D_ZOOM_OUT) {
        // Zoom out until the whole system is visible, then stop.
        camera3d_zoom(v, 1.0 / FOLLOW_ZOOM_STEP);
        Vector3 offset = Vector3Subtract(v->cam.target, v->cam.position);
        double dist = Vector3Length(offset) / WORLD_SCALE;
        if (dist > 4.0e11) { // ~2.7 AU past Neptune
            v->moving = false;
            v->mode = VIEW3D_FREE;
            v->target = -1;
        }
    }
}

bool camera3d_world_to_screen(const View3D *v, Vec3d world, Vector2 *out) {
    Vector3 p = to_raylib(world);
    // Simple perspective projection matching raylib's BeginMode3D.
    Vector3 rel = Vector3Subtract(p, v->cam.position);
    Vector3 f = Vector3Normalize(Vector3Subtract(v->cam.target, v->cam.position));
    Vector3 r = Vector3Normalize(Vector3CrossProduct(f, v->cam.up));
    Vector3 u = Vector3CrossProduct(r, f);

    double z = Vector3DotProduct(rel, f);
    if (z <= 0.0) return false;
    double x = Vector3DotProduct(rel, r);
    double y = Vector3DotProduct(rel, u);

    double tan_half = tan(v->cam.fovy * DEG2RAD_F / 2.0);
    double ndc_x = x / (z * tan_half * ((double)SCREEN_W / SCREEN_H));
    double ndc_y = y / (z * tan_half);

    out->x = (float)((ndc_x + 1.0) * 0.5 * SCREEN_W);
    out->y = (float)((1.0 - ndc_y) * 0.5 * SCREEN_H);
    return true;
}

Vector3 camera3d_to_raylib(Vec3d v) { return to_raylib(v); }

bool camera3d_screen_to_plane(const View3D *v, Vector2 screen, Vec3d *out) {
    Ray ray = GetScreenToWorldRay(screen, v->cam);

    // The ecliptic plane is simulation z = 0, which is raylib y = 0.
    if (fabsf(ray.direction.y) < 1e-9f) return false;

    float t = -ray.position.y / ray.direction.y;
    if (t < 0.0f) return false;

    Vector3 hit = Vector3Add(ray.position, Vector3Scale(ray.direction, t));
    *out = from_raylib(hit);
    return true;
}

