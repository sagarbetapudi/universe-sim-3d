// Simulation state, time control and the numeric integrator.
#ifndef SE2D_SIM_H
#define SE2D_SIM_H

#include "../core/types.h"

void sim_init(SimState *sim);
void sim_reset(SimState *sim);

// Advance the simulation by one frame. dt is signed: negative runs time
// backwards.
void sim_step(SimState *sim);

// Set the time-warp rate (simulated seconds per second of wall clock).
void sim_set_rate(SimState *sim, double seconds_per_second);

// Convert a warp rate to the slider position in [0,1] over the full
// logarithmic range, and back. Sign is carried separately by the caller.
double sim_rate_to_slider(double seconds_per_second);
double sim_slider_to_rate(double slider);

// Warp every body to an absolute simulation time, using the analytic
// Keplerian solution rather than integrating forward.
void sim_warp_to(SimState *sim, double target_seconds);

// Apply solar escape velocity to a body: its speed becomes the escape
// velocity at its current distance from the Sun, direction preserved.
void sim_apply_escape_velocity(SimState *sim, int body_index);

// Recompute the derived orbital quantities for every body.
void elements_update(SimState *sim);

#endif
