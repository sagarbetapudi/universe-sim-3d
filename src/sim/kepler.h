// Analytic Keplerian propagation: solve an orbit's state at a given time
// from its current state.
#ifndef SE2D_KEPLER_H
#define SE2D_KEPLER_H

#include "../core/types.h"

// Solve Kepler's equation M = E - e*sin(E) for the eccentric anomaly E.
// Uses Newton-Raphson with a bisection fallback; converges to 1e-12.
double kepler_solve_eccentric_anomaly(double mean_anomaly, double eccentricity);

// Propagate a two-body state (position and velocity relative to the Sun)
// forward by dt seconds along its Keplerian orbit.
void kepler_propagate(double mu, Vec2d pos, Vec2d vel, double dt,
                      Vec2d *out_pos, Vec2d *out_vel);

// Sample a full orbit ellipse into out[], returning the number of points
// written. The caller must size out[] to at least the returned count.
// Points are in world space, centred on the Sun.
int kepler_sample_orbit(double mu, Vec2d pos, Vec2d vel, double accuracy,
                         Vec2d *out, int max_points);

#endif
