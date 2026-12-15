// Analytic Keplerian propagation in 3D. The eccentric-anomaly solver is
// shared with the 2D sim; the propagation and sampling add the out-of-plane
// rotation by (Omega, i, omega).
#ifndef SE2D_KEPLER3D_H
#define SE2D_KEPLER3D_H

#include "../core/types.h"

// Propagate a two-body state (position and velocity relative to the Sun)
// forward by dt seconds along its 3D Keplerian orbit.
void kepler3d_propagate(double mu, Vec3d pos, Vec3d vel, double dt,
                        Vec3d *out_pos, Vec3d *out_vel);

// Sample a full 3D orbit into out[], returning the number of points written.
// Points are in world space, centred on the Sun.
int kepler3d_sample_orbit(double mu, Vec3d pos, Vec3d vel, double accuracy,
                          Vec3d *out, int max_points);

#endif
