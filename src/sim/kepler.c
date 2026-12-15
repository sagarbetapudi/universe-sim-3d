#include <math.h>
#include <stddef.h>
#include "../core/constants.h"
#include "kepler.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

double kepler_solve_eccentric_anomaly(double mean_anomaly, double eccentricity) {
    double M = fmod(mean_anomaly, 2.0 * M_PI);
    if (M < 0.0) M += 2.0 * M_PI;
    // fmod can land exactly on 2*pi after the += when mean_anomaly is just
    // below a multiple of 2*pi, which puts M outside [0, 2*pi) and breaks
    // both the Newton seed and the bisection bracket. Clamp it back in.
    if (M >= 2.0 * M_PI) M -= 2.0 * M_PI;
    if (eccentricity == 0.0) return M;

    double E = M;
    if (eccentricity > 0.8) {
        E = M + eccentricity * sin(M);
    }

    int converged = 0;
    for (int i = 0; i < 50; i++) {
        double f = E - eccentricity * sin(E) - M;
        double df = 1.0 - eccentricity * cos(E);
        if (fabs(df) < 1e-14) break;
        double dE = f / df;
        E -= dE;
        if (fabs(dE) < 1e-12) {
            converged = 1;
            break;
        }
    }

    if (!converged) {
        double low = 0.0;
        double high = 2.0 * M_PI;
        for (int i = 0; i < 60; i++) {
            E = 0.5 * (low + high);
            double f = E - eccentricity * sin(E) - M;
            if (fabs(f) < 1e-12) {
                converged = 1;
                break;
            }
            double f_low = low - eccentricity * sin(low) - M;
            if (f_low * f < 0.0) {
                high = E;
            } else {
                low = E;
            }
        }
    }
    return E;
}

void kepler_propagate(double mu, Vec2d pos, Vec2d vel, double dt,
                      Vec2d *out_pos, Vec2d *out_vel) {
    if (mu <= 0.0) {
        if (out_pos) *out_pos = pos;
        if (out_vel) *out_vel = vel;
        return;
    }

    double r0 = vec2d_len(pos);
    double v0 = vec2d_len(vel);
    if (r0 <= 0.0) {
        if (out_pos) *out_pos = pos;
        if (out_vel) *out_vel = vel;
        return;
    }

    double h = pos.x * vel.y - pos.y * vel.x;
    double p = (h * h) / mu;
    double energy = (v0 * v0 / 2.0) - (mu / r0);
    double a = -mu / (2.0 * energy);

    if (a <= 0.0) {
        // Hyperbolic or parabolic fallback: pass through or advance linearly
        if (out_pos) *out_pos = vec2d_add(pos, vec2d_scale(vel, dt));
        if (out_vel) *out_vel = vel;
        return;
    }

    double rdotv = pos.x * vel.x + pos.y * vel.y;
    double ex = (v0 * v0 / mu - 1.0 / r0) * pos.x - (rdotv / mu) * vel.x;
    double ey = (v0 * v0 / mu - 1.0 / r0) * pos.y - (rdotv / mu) * vel.y;
    double e = sqrt(ex * ex + ey * ey);

    double nu0;
    if (e < 1e-8) {
        nu0 = atan2(pos.y, pos.x);
    } else {
        double cosNu0 = (ex * pos.x + ey * pos.y) / (e * r0);
        double sinNu0 = (ex * pos.y - ey * pos.x) / (e * r0);
        nu0 = atan2(sinNu0, cosNu0);
    }

    double E0;
    if (e < 1e-8) {
        E0 = nu0;
    } else {
        double cosE0 = (e + cos(nu0)) / (1.0 + e * cos(nu0));
        double sinE0 = (sqrt(fmax(0.0, 1.0 - e * e)) * sin(nu0)) / (1.0 + e * cos(nu0));
        E0 = atan2(sinE0, cosE0);
    }

    double M0 = E0 - e * sin(E0);
    double n = sqrt(mu / (a * a * a));
    double M = fmod(M0 + n * dt, 2.0 * M_PI);
    if (M < 0.0) M += 2.0 * M_PI;

    double E = kepler_solve_eccentric_anomaly(M, e);

    double nu;
    if (e < 1e-8) {
        nu = E;
    } else {
        double cosNu = (cos(E) - e) / (1.0 - e * cos(E));
        double sinNu = (sqrt(fmax(0.0, 1.0 - e * e)) * sin(E)) / (1.0 - e * cos(E));
        nu = atan2(sinNu, cosNu);
    }

    double r = a * (1.0 - e * cos(E));
    double x_orb = r * cos(nu);
    double y_orb = r * sin(nu);

    double omega = atan2(ey, ex);
    double x = x_orb * cos(omega) - y_orb * sin(omega);
    double y = x_orb * sin(omega) + y_orb * cos(omega);

    double vx_orb = -sqrt(mu / p) * sin(nu);
    double vy_orb = sqrt(mu / p) * (e + cos(nu));
    double vx = vx_orb * cos(omega) - vy_orb * sin(omega);
    double vy = vx_orb * sin(omega) + vy_orb * cos(omega);

    if (out_pos) *out_pos = vec2d(x, y);
    if (out_vel) *out_vel = vec2d(vx, vy);
}

int kepler_sample_orbit(double mu, Vec2d pos, Vec2d vel, double accuracy,
                         Vec2d *out, int max_points) {
    if (max_points <= 0 || out == NULL) return 0;
    if (accuracy <= 0.0) accuracy = 0.005;

    double r0 = vec2d_len(pos);
    double v0 = vec2d_len(vel);
    if (r0 <= 0.0 || mu <= 0.0) return 0;

    double energy = (v0 * v0 / 2.0) - (mu / r0);
    double a = -mu / (2.0 * energy);
    if (a <= 0.0) return 0;

    double rdotv = pos.x * vel.x + pos.y * vel.y;
    double ex = (v0 * v0 / mu - 1.0 / r0) * pos.x - (rdotv / mu) * vel.x;
    double ey = (v0 * v0 / mu - 1.0 / r0) * pos.y - (rdotv / mu) * vel.y;
    double e = sqrt(ex * ex + ey * ey);
    double omega = atan2(ey, ex);

    int count = 0;
    for (double theta = 0.0; theta <= 2.0 * M_PI && count < max_points; theta += accuracy) {
        double denom = 1.0 + e * cos(theta - omega);
        if (fabs(denom) < 1e-12) denom = 1e-12;
        double distance = (a * (1.0 - e * e)) / denom;
        out[count] = vec2d(cos(theta) * distance, sin(theta) * distance);
        count++;
    }

    return count;
}
