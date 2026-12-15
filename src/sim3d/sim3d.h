// 3D simulation state, time control and the numeric integrator.
#ifndef SE2D_SIM3D_H
#define SE2D_SIM3D_H

#include "types3d.h"

void sim3d_init(SimState3D *sim);
void sim3d_reset(SimState3D *sim);

// Advance the simulation by one frame. `wall_dt` is the real time in
// seconds since the previous frame; the simulated step is the warp rate
// multiplied by it, so the clock runs at the requested speed whatever the
// frame rate is.
void sim3d_step(SimState3D *sim, double wall_dt);

// Set the time-warp rate (simulated seconds per second of wall clock).
void sim3d_set_rate(SimState3D *sim, double seconds_per_second);

// Convert a warp rate to the slider position in [0,1] over the full
// logarithmic range, and back. Sign is carried separately by the caller.
double sim3d_rate_to_slider(double seconds_per_second);
double sim3d_slider_to_rate(double slider);

// Warp every body to an absolute simulation time, using the analytic
// Keplerian solution rather than integrating forward.
void sim3d_warp_to(SimState3D *sim, double target_seconds);

// Apply solar escape velocity to a body: its speed becomes the escape
// velocity at its current distance from the Sun, direction preserved.
void sim3d_apply_escape_velocity(SimState3D *sim, int body_index);

// Merge every pair of overlapping bodies, conserving mass and momentum.
void sim3d_collide(SimState3D *sim);

// Add a new body to the simulation. Returns its index, or -1 if the
// simulation is full. The body starts active and gets an empty trail.
int sim3d_add_body(SimState3D *sim, const char *name, double mass, double radius,
                   Vec3d pos, Vec3d velocity, Color color);

// Remove a body and close the gap, so the body list stays compact.
void sim3d_remove_body(SimState3D *sim, int index);

// Recompute the derived orbital quantities for every body.
void sim3d_elements_update(SimState3D *sim);

// (Re)sample every body's orbit trail. Frees and reallocates the buffers.
void sim3d_sample_orbits(SimState3D *sim);

// Free the orbit-trail buffers.
void sim3d_free_orbits(SimState3D *sim);

#endif
