#include <math.h>
#include <stddef.h>
#include "../core/constants.h"
#include "kepler3d.h"
#include "../sim/kepler.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// Compute the orbital elements (a, e, Omega, i, omega, M0) from a 3D state.
// Returns false for a degenerate orbit.
static bool elements_from_state(double mu, Vec3d pos, Vec3d vel,
                                double *a_out, double *e_out,
                                double *Omega_out, double *i_out,
                                double *omega_out, double *M0_out) {
    double r = vec3d_len(pos);
    double v = vec3d_len(vel);
    if (r <= 0.0 || mu <= 0.0) return false;

    double energy = (v * v / 2.0) - (mu / r);
    double a = -mu / (2.0 * energy);

    // A negative semi-major axis means the body is on an escape
    // trajectory, which is a valid orbit. Only a parabolic orbit (energy
    // exactly zero, so a is infinite) has no usable elements here.
    if (!isfinite(a) || a == 0.0) return false;

    // Specific angular momentum vector h = r x v.
    Vec3d h = vec3d_cross(pos, vel);
    double h_mag = vec3d_len(h);
    if (h_mag <= 0.0) return false;

    // Eccentricity vector e = (v x h)/mu - r_hat.
    Vec3d e_vec = vec3d_sub(vec3d_scale(vec3d_cross(vel, h), 1.0 / mu),
                            vec3d_scale(pos, 1.0 / r));
    double e = vec3d_len(e_vec);

    // Inclination from h: cos(i) = h_z / |h|.
    double cos_i = h.z / h_mag;
    if (cos_i > 1.0) cos_i = 1.0;
    if (cos_i < -1.0) cos_i = -1.0;
    double inc = acos(cos_i);

    // Node vector n = z_hat x h (points at the ascending node).
    Vec3d n = vec3d(-h.y, h.x, 0.0);
    double n_mag = vec3d_len(n);

    double Omega = 0.0;
    if (n_mag > 1e-12) {
        double cos_O = n.x / n_mag;
        if (cos_O > 1.0) cos_O = 1.0;
        if (cos_O < -1.0) cos_O = -1.0;
        Omega = acos(cos_O);
        if (n.y < 0.0) Omega = 2.0 * M_PI - Omega;
    }

    double omega = 0.0;
    if (e > 1e-12) {
        if (n_mag > 1e-12) {
            double cos_w = vec3d_dot(n, e_vec) / (n_mag * e);
            if (cos_w > 1.0) cos_w = 1.0;
            if (cos_w < -1.0) cos_w = -1.0;
            omega = acos(cos_w);
            if (e_vec.z < 0.0) omega = 2.0 * M_PI - omega;
        } else {
            // Orbit is in the ecliptic plane; omega is the angle from x-axis to e.
            omega = atan2(e_vec.y, e_vec.x);
        }
    }

    // True anomaly nu from r and e_vec. Guard e≈0 so cos_nu stays sane.
    double nu;
    if (e > 1e-12) {
        double cos_nu = vec3d_dot(e_vec, pos) / (e * r);
        if (cos_nu > 1.0) cos_nu = 1.0;
        if (cos_nu < -1.0) cos_nu = -1.0;
        nu = acos(cos_nu);
        if (vec3d_dot(pos, vel) < 0.0) nu = 2.0 * M_PI - nu;
    } else {
        // Circular orbit: nu is the angle from the node line to pos.
        nu = atan2(pos.y, pos.x);
        if (nu < 0.0) nu += 2.0 * M_PI;
    }

    // Eccentric anomaly from true anomaly. For e≈0, E = nu = M.
    // For e > 1 the orbit is hyperbolic and uses the hyperbolic anomaly
    // instead, which has its own mean-anomaly formula.
    double E;
    double M0;
    if (e < 1e-8) {
        E = fmod(nu, 2.0 * M_PI);
        if (E < 0.0) E += 2.0 * M_PI;
        M0 = E - e * sin(E);
        if (M0 < 0.0) M0 += 2.0 * M_PI;
    } else if (e > 1.0) {
        // Hyperbolic: tanh(H/2) = sqrt((e-1)/(e+1)) * tan(nu/2).
        double k = sqrt((e - 1.0) / (e + 1.0));
        double half_nu = nu / 2.0;
        double t = k * tan(half_nu);
        double H = 2.0 * atanh(t);
        M0 = e * sinh(H) - H;
    } else {
        E = atan2(sqrt(1.0 - e * e) * sin(nu), e + cos(nu));
        if (E < 0.0) E += 2.0 * M_PI;
        M0 = E - e * sin(E);
        if (M0 < 0.0) M0 += 2.0 * M_PI;
    }

    *a_out = a;
    *e_out = e;
    *Omega_out = Omega;
    *i_out = inc;
    *omega_out = omega;
    *M0_out = M0;
    return true;
}

// Rotate a perifocal (orbital-plane) vector into world (ecliptic) space by
// the three Euler angles: Rz(Omega) * Rx(i) * Rz(omega).
static Vec3d perifocal_to_world(Vec3d v, double Omega, double i, double omega) {
    Vec3d r = vec3d_rotate(v, vec3d(0, 0, 1), omega);
    r = vec3d_rotate(r, vec3d(1, 0, 0), i);
    r = vec3d_rotate(r, vec3d(0, 0, 1), Omega);
    return r;
}

void kepler3d_propagate(double mu, Vec3d pos, Vec3d vel, double dt,
                        Vec3d *out_pos, Vec3d *out_vel) {
    if (mu <= 0.0) {
        if (out_pos) *out_pos = pos;
        if (out_vel) *out_vel = vel;
        return;
    }

    double a, e, Omega, i, omega, M0;
    if (!elements_from_state(mu, pos, vel, &a, &e, &Omega, &i, &omega, &M0)) {
        if (out_pos) *out_pos = pos;
        if (out_vel) *out_vel = vel;
        return;
    }

    double nu, r, p;

    if (e > 1.0) {
        // Hyperbolic trajectory: the mean anomaly grows without bound and
        // the body never returns.
        double n = sqrt(mu / (-a * -a * -a));   // a is negative here
        double M = M0 + n * dt;

        // Solve M = e*sinh(H) - H for the hyperbolic anomaly H.
        double H = M / (e - 1.0);
        for (int k = 0; k < 60; k++) {
            double f = e * sinh(H) - H - M;
            double df = e * cosh(H) - 1.0;
            if (fabs(df) < 1e-12) break;
            double step = f / df;
            H -= step;
            if (fabs(step) < 1e-12) break;
        }

        double cosh_H = cosh(H);
        double sinh_H = sinh(H);
        double denom = (e * cosh_H - 1.0);

        r = a * (1.0 - e * cosh_H);   // a is negative, so r stays positive
        p = a * (1.0 - e * e);        // negative times negative, so positive

        // True anomaly from the hyperbolic anomaly.
        double cos_nu = (cosh_H - e) / denom;
        double sin_nu = (sqrt(e * e - 1.0) * sinh_H) / denom;
        nu = atan2(sin_nu, cos_nu);
    } else {
        double n = sqrt(mu / (a * a * a));
        double M = fmod(M0 + n * dt, 2.0 * M_PI);
        if (M < 0.0) M += 2.0 * M_PI;

        double E = kepler_solve_eccentric_anomaly(M, e);

        if (e < 1e-8) {
            nu = E;
        } else {
            double cos_nu = (cos(E) - e) / (1.0 - e * cos(E));
            double sin_nu = (sqrt(fmax(0.0, 1.0 - e * e)) * sin(E)) / (1.0 - e * cos(E));
            nu = atan2(sin_nu, cos_nu);
        }

        r = a * (1.0 - e * cos(E));
        p = a * (1.0 - e * e);
    }

    // Perifocal position and velocity.
    Vec3d pos_pf = vec3d(r * cos(nu), r * sin(nu), 0.0);
    double v_scale = sqrt(mu / p);
    Vec3d vel_pf = vec3d(-v_scale * sin(nu), v_scale * (e + cos(nu)), 0.0);

    if (out_pos) *out_pos = perifocal_to_world(pos_pf, Omega, i, omega);
    if (out_vel) *out_vel = perifocal_to_world(vel_pf, Omega, i, omega);
}

int kepler3d_sample_orbit(double mu, Vec3d pos, Vec3d vel, double accuracy,
                          Vec3d *out, int max_points) {
    if (max_points <= 0 || out == NULL) return 0;
    if (accuracy <= 0.0) accuracy = 0.005;

    double a, e, Omega, i, omega, M0;
    if (!elements_from_state(mu, pos, vel, &a, &e, &Omega, &i, &omega, &M0)) {
        return 0;
    }

    // A closed orbit sweeps the full circle. An escape trajectory (a < 0,
    // e > 1) only sweeps the arc out to the asymptote, where the true
    // anomaly reaches nu_inf with cos(nu_inf) = -1/e.
    double nu_max = M_PI;
    if (a < 0.0 || e > 1.0) {
        double cos_inf = -1.0 / e;
        if (cos_inf < -1.0) cos_inf = -1.0;
        nu_max = acos(cos_inf);
        if (nu_max <= 0.0) return 0;
    }

    int count = 0;
    for (double theta = -nu_max; theta <= nu_max && count < max_points; theta += accuracy) {
        // theta is the true anomaly measured from perihelion, so the radius
        // uses cos(theta). The perifocal frame is rotated by omega below, which
        // is what places the point at the right longitude.
        double denom = 1.0 + e * cos(theta);
        if (fabs(denom) < 1e-12) denom = 1e-12;
        double distance = (a * (1.0 - e * e)) / denom;
        if (distance < 0.0) distance = -distance;
        Vec3d pf = vec3d(cos(theta) * distance, sin(theta) * distance, 0.0);
        out[count] = perifocal_to_world(pf, Omega, i, omega);
        count++;
    }

    return count;
}
