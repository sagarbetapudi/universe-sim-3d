// 3D physics self-checks. Mirrors the 2D suite but on Vec3d, plus checks
// that prove the out-of-plane (inclination) handling actually works.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "../src/core/constants.h"
#include "../src/sim3d/types3d.h"
#include "../src/sim3d/sim3d.h"
#include "../src/sim3d/kepler3d.h"
#include "../src/sim/kepler.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static int failures = 0;

static void check(const char *name, bool ok, const char *detail) {
    if (ok) {
        printf("  ok   %s\n", name);
    } else {
        printf("  FAIL %s: %s\n", name, detail);
        failures++;
    }
}

int main(void) {
    printf("Solar Explorer 3D - physics self-checks\n\n");
    char dbuf[128];

    double mu = G * 1.9891e30; // Sun

    // --- Kepler's third law (Earth) ---
    {
        double a = 1.496e11; // 1 AU
        double period = 2.0 * M_PI * sqrt(a * a * a / mu);
        double years = period / (365.25 * 24.0 * 3600.0);
        char d[128];
        snprintf(d, sizeof(d), "%.6f yr", years);
        check("Kepler's third law (Earth)", fabs(years - 1.0) < 1e-3, d);
    }

    // --- circular orbit speed ---
    {
        double r = 1.496e11;
        double v = sqrt(mu / r);
        double km_s = v / 1000.0;
        char d[128];
        snprintf(d, sizeof(d), "%.3f km/s", km_s);
        check("circular orbit speed (Earth)", fabs(km_s - 29.78) < 0.1, d);
    }

    // --- angular momentum conserved over one period (3D) ---
    {
        double r = 1.496e11;
        double v = sqrt(mu / r);
        Vec3d pos = vec3d(r, 0, 0);
        Vec3d vel = vec3d(0, v, 0);
        double h0 = vec3d_len(vec3d_cross(pos, vel));
        double period = 2.0 * M_PI * sqrt(r * r * r / mu);
        Vec3d p1, v1;
        kepler3d_propagate(mu, pos, vel, period, &p1, &v1);
        double h1 = vec3d_len(vec3d_cross(p1, v1));
        char d[128];
        snprintf(d, sizeof(d), "h0=%.6e h1=%.6e", h0, h1);
        check("angular momentum conserved over 1 year (3D)",
              fabs(h1 - h0) / h0 < 1e-6, d);
    }

    // --- circular orbit closes after one period (3D) ---
    {
        double r = 1.496e11;
        double v = sqrt(mu / r);
        Vec3d pos = vec3d(r, 0, 0);
        Vec3d vel = vec3d(0, v, 0);
        double period = 2.0 * M_PI * sqrt(r * r * r / mu);
        Vec3d p1, v1;
        kepler3d_propagate(mu, pos, vel, period, &p1, &v1);
        double error = vec3d_len(vec3d_sub(p1, pos)) / r;
        char d[128];
        snprintf(d, sizeof(d), "positional error %.3e of radius", error);
        check("circular orbit closes after one period (3D)", error < 1e-5, d);
    }

    // --- INCLINATION: a tilted circular orbit must leave the z=0 plane ---
    {
        double r = 1.496e11;
        double v = sqrt(mu / r);
        // Tilt 30 degrees around the x-axis.
        double inc = 30.0 * M_PI / 180.0;
        Vec3d pos = vec3d_rotate(vec3d(r, 0, 0), vec3d(1, 0, 0), inc);
        Vec3d vel = vec3d_rotate(vec3d(0, v, 0), vec3d(1, 0, 0), inc);

        double max_z = 0.0;
        double period = 2.0 * M_PI * sqrt(r * r * r / mu);
        for (int k = 0; k <= 100; k++) {
            double dt = period * k / 100.0;
            Vec3d p, vout;
            kepler3d_propagate(mu, pos, vel, dt, &p, &vout);
            if (fabs(p.z) > max_z) max_z = fabs(p.z);
        }
        char d[128];
        snprintf(d, sizeof(d), "max |z| = %.6e m (expected ~ %.3e)", max_z, r * sin(inc));
        // z should reach ~r*sin(30°) = 0.5r at the quarter points.
        check("inclined orbit leaves the ecliptic plane",
              max_z > 0.4 * r && max_z < 0.6 * r, d);
    }

    // --- inclined orbit stays at constant radius (energy conserved) ---
    {
        double r = 1.496e11;
        double v = sqrt(mu / r);
        double inc = 7.0 * M_PI / 180.0;
        Vec3d pos = vec3d_rotate(vec3d(r, 0, 0), vec3d(1, 0, 0), inc);
        Vec3d vel = vec3d_rotate(vec3d(0, v, 0), vec3d(1, 0, 0), inc);
        double period = 2.0 * M_PI * sqrt(r * r * r / mu);
        double worst = 0.0;
        for (int k = 0; k <= 50; k++) {
            Vec3d p, vout;
            kepler3d_propagate(mu, pos, vel, period * k / 50.0, &p, &vout);
            double err = fabs(vec3d_len(p) - r) / r;
            if (err > worst) worst = err;
        }
        char d[128];
        snprintf(d, sizeof(d), "worst radius drift %.3e", worst);
        check("inclined circular orbit radius stable", worst < 1e-6, d);
    }

    // --- Kepler equation inverted (shared solver, sanity) ---
    {
        double worst = 0.0;
        for (double e = 0.0; e <= 0.9; e += 0.1) {
            for (double M = -M_PI; M <= M_PI; M += 0.3) {
                double E = kepler_solve_eccentric_anomaly(M, e);
                double Mred = fmod(M, 2.0 * M_PI);
                if (Mred < 0.0) Mred += 2.0 * M_PI;
                double residual = fabs(fmod((E - e * sin(E)) - Mred + M_PI, 2.0 * M_PI) - M_PI);
                if (residual > worst) worst = residual;
            }
        }
        char d[128];
        snprintf(d, sizeof(d), "worst residual %.3e", worst);
        check("Kepler equation inverted", worst < 1e-10, d);
    }

    // --- full sim: integrator stays finite over 10 simulated years ---
    {
        SimState3D sim;
        sim3d_init(&sim);
        sim3d_set_rate(&sim, 31557600.0); // 1 yr per wall second
        // step 10 years: 1000 frames of 1/100 s each
        for (int f = 0; f < 1000; f++) sim3d_step(&sim, 0.01);
        bool finite = true;
        for (int i = 0; i < BODY_COUNT; i++) {
            if (!isfinite(sim.bodies[i].pos.x) || !isfinite(sim.bodies[i].pos.y) ||
                !isfinite(sim.bodies[i].pos.z)) finite = false;
        }
        check("3D integrator stays finite over 10 simulated years", finite, "");
        sim3d_free_orbits(&sim);
    }

    // --- Earth semi-major axis stable over 10 years (3D) ---
    {
        SimState3D sim;
        sim3d_init(&sim);
        double a0 = sim.bodies[BODY_EARTH].semiMajorAxis;
        sim3d_set_rate(&sim, 31557600.0);
        for (int f = 0; f < 1000; f++) sim3d_step(&sim, 0.01);
        double a1 = sim.bodies[BODY_EARTH].semiMajorAxis;
        char d[128];
        snprintf(d, sizeof(d), "a0=%.6e a1=%.6e drift=%.3e", a0, a1, fabs(a1 - a0) / a0);
        check("Earth semi-major axis stable over 10 years (3D)",
              fabs(a1 - a0) / a0 < 1e-3, d);
        sim3d_free_orbits(&sim);
    }

    // --- all planets start on valid orbits and are tilted ---
    {
        SimState3D sim;
        sim3d_init(&sim);
        bool valid = true;
        bool any_tilted = false;
        for (int i = BODY_MERCURY; i < BODY_COUNT; i++) {
            Body3D *b = &sim.bodies[i];
            if (!(b->semiMajorAxis > 0.0) || !(b->eccentricity >= 0.0) ||
                !isfinite(b->pos.z)) valid = false;
            if (fabs(b->pos.z) > 1e7) any_tilted = true; // z nonzero => tilted
        }
        check("all planets start on valid 3D orbits", valid, "");
        check("at least one planet is out of the ecliptic plane", any_tilted, "all z≈0");
        sim3d_free_orbits(&sim);
    }

    // --- reset restores the exact initial 3D state ---
    {
        SimState3D sim;
        sim3d_init(&sim);
        Vec3d p0 = sim.bodies[BODY_EARTH].pos;
        Vec3d v0 = sim.bodies[BODY_EARTH].velocity;
        sim3d_set_rate(&sim, 1e6);
        for (int f = 0; f < 100; f++) sim3d_step(&sim, 0.01);
        sim3d_reset(&sim);
        Vec3d p1 = sim.bodies[BODY_EARTH].pos;
        Vec3d v1 = sim.bodies[BODY_EARTH].velocity;
        bool same = vec3d_len(vec3d_sub(p0, p1)) < 1e-3 &&
                    vec3d_len(vec3d_sub(v0, v1)) < 1e-9;
        check("reset restores the exact initial 3D state", same, "");
        sim3d_free_orbits(&sim);
    }

    // --- orbit sampling respects the cap and is 3D ---
    {
        SimState3D sim;
        sim3d_init(&sim);
        bool capped = true;
        bool any_3d = false;
        for (int i = BODY_MERCURY; i < BODY_COUNT; i++) {
            if (sim.orbitPointCount[i] > 4096) capped = false;
            if (sim.orbitPointCount[i] <= 0) capped = false;
            for (int j = 0; j < sim.orbitPointCount[i]; j++) {
                if (fabs(sim.orbitPoints[i][j].z) > 1e6) { any_3d = true; break; }
            }
        }
        check("3D orbit sampling never exceeds the cap", capped, "");
        check("3D orbit samples have nonzero z for inclined orbits", any_3d, "all z≈0");
        sim3d_free_orbits(&sim);
    }

    // --- warp_to lands at the target time ---
    {
        SimState3D sim;
        sim3d_init(&sim);
        double target = 31557600.0; // 1 year
        sim3d_warp_to(&sim, target);
        char d[128];
        snprintf(d, sizeof(d), "elapsed=%.3e target=%.3e", sim.elapsed, target);
        check("sim3d_warp_to lands at the target time",
              fabs(sim.elapsed - target) < 1.0, d);
        sim3d_free_orbits(&sim);
    }

    // --- every planet sits on its own orbit trail ---
    // The sampled trail must pass through the body's current position, or
    // the drawn ring and the moving planet do not belong to each other.
    {
        SimState3D sim;
        sim3d_init(&sim);
        sim3d_elements_update(&sim);
        sim3d_sample_orbits(&sim);

        bool on_trail = true;
        double worst = 0.0;
        char worst_name[32] = "";
        for (int i = BODY_MERCURY; i < BODY_COUNT; i++) {
            Body3D *b = &sim.bodies[i];
            Vec3d *pts = sim.orbitPoints[i];
            int n = sim.orbitPointCount[i];
            if (!pts || n < 2) { on_trail = false; continue; }

            double best = 1e30;
            for (int j = 0; j < n; j++) {
                double d = vec3d_len(vec3d_sub(pts[j], b->pos));
                if (d < best) best = d;
            }
            double r = vec3d_len(b->pos);
            double err_pct = (r > 0.0) ? 100.0 * best / r : 100.0;
            if (err_pct > worst) {
                worst = err_pct;
                snprintf(worst_name, sizeof(worst_name), "%s", b->name);
            }
            if (err_pct > 1.0) on_trail = false;
        }
        char d[128];
        snprintf(d, sizeof(d), "worst=%s at %.3f%% of its radius", worst_name, worst);
        check("planets lie on their own orbit trails", on_trail, d);
        sim3d_free_orbits(&sim);
    }

    // --- the clock runs at the requested rate regardless of frame rate ---
    // One second of wall time must advance the sim by exactly `rate`
    // seconds, whether that second is drawn as 100 frames or 60.
    {
        SimState3D a, b;
        sim3d_init(&a);
        sim3d_init(&b);
        sim3d_set_rate(&a, 86400.0);
        sim3d_set_rate(&b, 86400.0);

        for (int f = 0; f < 100; f++) sim3d_step(&a, 0.01);   // 100 fps
        for (int f = 0; f < 60; f++) sim3d_step(&b, 1.0 / 60.0); // 60 fps

        char d[128];
        snprintf(d, sizeof(d), "100fps=%.1f 60fps=%.1f want %.1f",
                 a.elapsed, b.elapsed, 86400.0);
        check("clock speed does not depend on frame rate",
              fabs(a.elapsed - 86400.0) < 1.0 &&
              fabs(b.elapsed - 86400.0) < 1.0, d);
        sim3d_free_orbits(&a);
        sim3d_free_orbits(&b);
    }

    // --- bodies attract each other, not just the Sun ---
    {
        SimState3D sim;
        sim3d_init(&sim);
        for (int i = 2; i < sim.bodyCount; i++) sim.bodies[i].active = false;
        sim.bodyCount = 2;

        sim.bodies[0].mass = 1.0e24;
        sim.bodies[0].radius = 1.0e7;
        sim.bodies[0].pos = vec3d(0, 0, 0);
        sim.bodies[0].velocity = vec3d(0, 0, 0);

        sim.bodies[1].mass = 1.0e24;
        sim.bodies[1].radius = 1.0e7;
        sim.bodies[1].pos = vec3d(1.0e9, 0, 0);
        sim.bodies[1].velocity = vec3d(0, 0, 0);

        double sep0 = 1.0e9;
        sim3d_set_rate(&sim, 1.0);
        for (int i = 0; i < 100; i++) sim3d_step(&sim, 0.01);

        double sep1 = vec3d_len(vec3d_sub(sim.bodies[1].pos, sim.bodies[0].pos));

        // Both bodies must move toward each other.
        bool closer = (sep1 < sep0) && (sim.bodies[0].pos.x > 0.0);
        char d[128];
        snprintf(d, sizeof(d), "sep %.4e -> %.4e, body0 x=%.4e", sep0, sep1, sim.bodies[0].pos.x);
        check("bodies attract each other (mutual gravity)", closer, d);

        // Momentum must be conserved: they drift the same way.
        double p0 = sim.bodies[0].mass * sim.bodies[0].velocity.x;
        double p1 = sim.bodies[1].mass * sim.bodies[1].velocity.x;
        snprintf(d, sizeof(d), "p0=%.4e p1=%.4e", p0, p1);
        check("mutual gravity conserves momentum", fabs(p0 + p1) < 1e-3 * fabs(p1), d);
        sim3d_free_orbits(&sim);
    }

    // --- softening keeps coincident bodies finite ---
    {
        SimState3D sim;
        sim3d_init(&sim);
        for (int i = 2; i < sim.bodyCount; i++) sim.bodies[i].active = false;
        sim.bodyCount = 2;

        sim.bodies[0].mass = 1.0e30;
        sim.bodies[0].radius = 1.0;
        sim.bodies[0].pos = vec3d(0, 0, 0);
        sim.bodies[1].mass = 1.0e30;
        sim.bodies[1].radius = 1.0;
        sim.bodies[1].pos = vec3d(0, 0, 0);   // exactly on top
        sim.bodies[1].velocity = vec3d(0, 0, 0);

        sim3d_set_rate(&sim, 1.0);
        for (int i = 0; i < 100; i++) sim3d_step(&sim, 0.01);

        bool finite = isfinite(sim.bodies[0].velocity.x) &&
                      isfinite(sim.bodies[1].velocity.x) &&
                      isfinite(sim.bodies[0].pos.x);
        check("softening prevents a singularity at zero separation", finite, "");
        sim3d_free_orbits(&sim);
    }

    // --- overlapping bodies merge, conserving mass, volume and momentum ---
    {
        SimState3D sim;
        sim3d_init(&sim);
        for (int i = 2; i < sim.bodyCount; i++) sim.bodies[i].active = false;
        sim.bodyCount = 2;

        sim.bodies[0].mass = 1.0e24;
        sim.bodies[0].radius = 1.0e7;
        sim.bodies[0].pos = vec3d(0, 0, 0);
        sim.bodies[0].velocity = vec3d(10, 0, 0);

        sim.bodies[1].mass = 3.0e24;
        sim.bodies[1].radius = 2.0e7;
        sim.bodies[1].pos = vec3d(1.0e7, 0, 0);   // overlapping
        sim.bodies[1].velocity = vec3d(30, 0, 0);

        double m_before = sim.bodies[0].mass + sim.bodies[1].mass;
        double p_before = sim.bodies[0].mass * sim.bodies[0].velocity.x +
                          sim.bodies[1].mass * sim.bodies[1].velocity.x;

        sim3d_collide(&sim);

        int live = 0;
        for (int i = 0; i < sim.bodyCount; i++) if (sim.bodies[i].active) live++;
        char d[128];
        snprintf(d, sizeof(d), "live=%d", live);
        check("overlapping bodies merge into one", live == 1, d);

        int keep = sim.bodies[0].active ? 0 : 1;
        snprintf(d, sizeof(d), "before=%.4e after=%.4e", m_before, sim.bodies[keep].mass);
        check("merge conserves mass",
              fabs(sim.bodies[keep].mass - m_before) < 1e-6 * m_before, d);

        // Volume is preserved: r^3 = r0^3 + r1^3.
        double r_expect = cbrt(pow(1.0e7, 3) + pow(2.0e7, 3));
        double r_actual = sim.bodies[keep].radius;
        snprintf(d, sizeof(d), "got=%.6e want=%.6e", r_actual, r_expect);
        check("merge preserves combined volume",
              fabs(r_actual - r_expect) / r_expect < 1e-9, d);

        double p_after = sim.bodies[keep].mass * sim.bodies[keep].velocity.x;
        snprintf(d, sizeof(d), "before=%.6e after=%.6e", p_before, p_after);
        check("merge conserves momentum",
              fabs(p_after - p_before) < 1e-6 * fabs(p_before), d);
        sim3d_free_orbits(&sim);
    }

    // --- an escaping body still gets a visible path ---
    // 60 km/s at 1 AU exceeds the 51.5 km/s escape velocity, so this is a
    // hyperbolic orbit with no closed path.
    {
        SimState3D sim;
        sim3d_init(&sim);
        int idx = sim3d_add_body(&sim, "Escapee", 1.0e22, 5.0e5,
                                 vec3d(1.0e11, 0, 0), vec3d(0, 60000.0, 0),
                                 (Color){140, 130, 120, 255});
        int n = sim.orbitPointCount[idx];
        char d[128];
        snprintf(d, sizeof(d), "points=%d", n);
        check("an escaping body gets an orbit path", n >= 2, d);

        // Every sampled radius must be positive and finite.
        bool ok = true;
        for (int j = 0; j < n; j++) {
            double rr = vec3d_len(sim.orbitPoints[idx][j]);
            if (!(rr > 0.0) || !isfinite(rr)) ok = false;
        }
        check("the escape path has valid radii", ok, "");

        // And the body must sit on that path.
        double best = 1e30;
        for (int j = 0; j < n; j++) {
            double dd = vec3d_len(vec3d_sub(sim.orbitPoints[idx][j], sim.bodies[idx].pos));
            if (dd < best) best = dd;
        }
        snprintf(d, sizeof(d), "gap %.4e m", best);
        check("an escaping body lies on its path",
              100.0 * best / vec3d_len(sim.bodies[idx].pos) < 1.0, d);
        sim3d_free_orbits(&sim);
    }

    // --- bodies can be added and removed safely ---
    {
        SimState3D sim;
        sim3d_init(&sim);
        int before = sim.bodyCount;

        int idx = sim3d_add_body(&sim, "Test Rock", 1.0e21, 2.0e5,
                                 vec3d(2.0e11, 0, 0), vec3d(0, 30000.0, 0),
                                 (Color){140, 130, 120, 255});
        snprintf(dbuf, sizeof(dbuf), "index=%d count=%d", idx, sim.bodyCount);
        check("a body can be added", idx == before && sim.bodyCount == before + 1, dbuf);

        // It must move under gravity.
        sim3d_set_rate(&sim, 31557600.0);
        Vec3d p0 = sim.bodies[idx].pos;
        for (int f = 0; f < 100; f++) sim3d_step(&sim, 0.01);
        snprintf(dbuf, sizeof(dbuf), "moved %.4e m",
                 vec3d_len(vec3d_sub(sim.bodies[idx].pos, p0)));
        check("an added body is simulated",
              vec3d_len(vec3d_sub(sim.bodies[idx].pos, p0)) > 0.0, dbuf);

        sim3d_remove_body(&sim, idx);
        snprintf(dbuf, sizeof(dbuf), "count=%d", sim.bodyCount);
        check("a body can be removed", sim.bodyCount == before, dbuf);
        check("the vacated slot is safe to read",
              !sim.bodies[idx].active && sim.bodies[idx].name != NULL, "");
        sim3d_free_orbits(&sim);
    }

    printf("\n%s (%d failure%s)\n", failures == 0 ? "PASS" : "FAIL", failures,
           failures == 1 ? "" : "s");
    return failures ? 1 : 0;
}
