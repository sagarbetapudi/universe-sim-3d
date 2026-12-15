// 3D camera wrapping raylib's Camera3D, with the same follow-transition
// state machine as the 2D View.
#ifndef SE2D_CAMERA3D_H
#define SE2D_CAMERA3D_H

#include <raylib.h>
#include "../sim3d/types3d.h"

typedef enum {
    VIEW3D_FREE = 0,
    VIEW3D_FOLLOW,
    VIEW3D_ZOOM_OUT,
} ViewMode3D;

typedef struct {
    Camera3D cam;       // raylib camera
    ViewMode3D mode;
    int target;         // body index the camera is moving to, -1 for none
    bool moving;
} View3D;

void camera3d_init(View3D *v);

// Orbit the camera by a mouse delta (radians).
void camera3d_orbit(View3D *v, Vector2 mouse_delta);

// Dolly toward/away from the target by a factor.
void camera3d_zoom(View3D *v, double factor);

// Pan the target in the camera's screen plane by a pixel delta.
void camera3d_pan(View3D *v, Vector2 mouse_delta);

// Fly the camera: move camera and target together along the camera's
// forward/right axes. `forward` and `right` are -1..1 axis inputs and `dt`
// is the frame time in seconds. Speed scales with the camera distance so it
// feels the same at any zoom level.
void camera3d_move(View3D *v, float forward, float right, float dt);

// Begin an animated transition to a body. Pass -1 to zoom out.
void camera3d_follow(View3D *v, int body_index);

// Cancel any in-flight transition.
void camera3d_stop(View3D *v);

// Advance the follow transition and the camera. Call once per frame.
void camera3d_update(View3D *v, SimState3D *sim);

// On-screen radius of a body in pixels, given its world radius and the
// camera distance. Applies the projection scale.
double camera3d_body_radius_px(const View3D *v, double world_radius);

// Project a world point to screen pixels. Returns false if behind the camera.
bool camera3d_world_to_screen(const View3D *v, Vec3d world, Vector2 *out);

// Intersect a screen ray with the ecliptic plane (simulation z = 0).
// Returns false when the ray is parallel to the plane or points away from
// it. `out` receives the world position in metres.
bool camera3d_screen_to_plane(const View3D *v, Vector2 screen, Vec3d *out);

// World-to-raylib scale helpers for the renderer.
#define CAMERA3D_WORLD_SCALE 1.0e-9
Vector3 camera3d_to_raylib(Vec3d v);

#endif
