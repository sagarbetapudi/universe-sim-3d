#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "../core/constants.h"
#include "sim3d.h"
#include "kepler3d.h"
#include "../sim/bodies_data.h"

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef DEG2RAD
#define DEG2RAD (M_PI / 180.0)
#endif

#define WARP_MIN_SECONDS 0.01
#define MAX_ORBIT_POINTS 4096

// Build a body's initial 3D state from the catalogue. The ecliptic-plane
// position/velocity is tilted out of the plane by the body's inclination,
// rotated around the line of nodes (the x-axis here, since initialAngle
// already places the body in the plane).
static void body3d_load_initial(Body3D *b, const BodyData *d) {
    double angle = d->initialAngle * DEG2RAD;
    double dist = d->initialDistance;

    // Radial + tangential in the ecliptic plane.
    double vr = d->initialRadialVelocity;
    double vt = d->initialTangentialVelocity;
    Vec3d pos_plane = vec3d(cos(angle) * dist, sin(angle) * dist, 0.0);
    Vec3d vel_plane = vec3d(
        vr * cos(angle) - vt * sin(angle),
        vr * sin(angle) + vt * cos(angle),
        0.0);

    // Tilt the orbit plane by inclination around the x-axis (line of nodes).
    double inc = d->inclination * DEG2RAD;
    b->pos = vec3d_rotate(pos_plane, vec3d(1, 0, 0), inc);
    b->velocity = vec3d_rotate(vel_plane, vec3d(1, 0, 0), inc);
}

void sim3d_init(SimState3D *sim) {
    if (!sim) return;
    memset(sim, 0, sizeof(*sim));

    sim->rate = 0.0;
    sim->elapsed = 0.0;
    sim->running = true;
    sim->planetRotation = true;
    sim->showOrbits = true;
    sim->showGrid = true;
    sim->orbitAccuracy = 0.005;
    sim->minRadius = 8.0;
    sim->bodyCount = BODY_COUNT;

    for (int i = 0; i < BODY_COUNT; i++) {
        const BodyData *d = &BODY_DATA[i];
        Body3D *b = &sim->bodies[i];

        b->active = true;
        b->name = d->name;
        b->mass = d->mass;
        b->radius = d->radius;
        b->initialDistance = d->initialDistance;
        b->initialAngle = d->initialAngle;
        b->initialRadialVelocity = d->initialRadialVelocity;
        b->initialTangentialVelocity = d->initialTangentialVelocity;
        b->averageDistance = d->averageDistance;
        b->rotationPeriod = d->rotationPeriod;
        b->axialTilt = d->axialTilt;
        b->inclination = d->inclination;
        b->bondAlbedo = d->bondAlbedo;
        b->temperature = d->temperature;
        b->meanMolarMass = d->meanMolarMass;
        b->color = (Color){d->r, d->g, d->b, 255};

        if (i == BODY_SUN) {
            b->pos = vec3d(0, 0, 0);
            b->velocity = vec3d(0, 0, 0);
        } else {
            body3d_load_initial(b, d);
        }

        b->drawPos = (Vector3){0, 0, 0};
        b->drawRadius = 0.0f;
        sim->orbitPoints[i] = NULL;
        sim->orbitPointCount[i] = 0;
    }

    sim3d_elements_update(sim);
    sim3d_sample_orbits(sim);
}

void sim3d_reset(SimState3D *sim) {
    if (!sim) return;
    sim3d_free_orbits(sim);
    sim->bodyCount = BODY_COUNT;
    for (int i = 0; i < BODY_COUNT; i++) {
        const BodyData *d = &BODY_DATA[i];
        Body3D *b = &sim->bodies[i];
        b->active = true;
        b->mass = d->mass;
        b->radius = d->radius;
        if (i == BODY_SUN) {
            b->pos = vec3d(0, 0, 0);
            b->velocity = vec3d(0, 0, 0);
        } else {
            body3d_load_initial(b, d);
        }
    }
    sim->elapsed = 0.0;
    sim3d_elements_update(sim);
    sim3d_sample_orbits(sim);
}

void sim3d_step(SimState3D *sim, double wall_dt) {
    if (!sim) return;

    // The rate is in simulated seconds per second of wall clock, so the step
    // must use the real frame time. Dividing by a fixed frame rate instead
    // makes the simulation run slow on any machine that misses that rate.
    double dt = sim->rate * wall_dt;
    if (dt == 0.0) return;
    sim->elapsed += dt;

    // Mutual gravity: every live body pulls on every other one. The Sun is
    // included, so the system stays centred on its own barycentre and the
    // planets perturb each other.
    //
    // Plummer softening keeps the acceleration finite when two bodies pass
    // through each other: the distance used is sqrt(r^2 + eps^2).
    static Vec3d accel[MAX_BODIES];
    const double eps2 = SOFTENING_LENGTH * SOFTENING_LENGTH;

    for (int i = 0; i < sim->bodyCount; i++) {
        accel[i] = vec3d(0, 0, 0);
    }

    for (int i = 0; i < sim->bodyCount; i++) {
        Body3D *a = &sim->bodies[i];
        if (!a->active) continue;

        for (int j = i + 1; j < sim->bodyCount; j++) {
            Body3D *b = &sim->bodies[j];
            if (!b->active) continue;

            double dx = b->pos.x - a->pos.x;
            double dy = b->pos.y - a->pos.y;
            double dz = b->pos.z - a->pos.z;

            double r2 = dx * dx + dy * dy + dz * dz;
            double soft_r2 = r2 + eps2;
            double inv_r = 1.0 / sqrt(soft_r2);
            double inv_r3 = inv_r * inv_r * inv_r;

            // Each body feels the other's mass along the separation.
            double fa = G * b->mass * inv_r3;
            double fb = G * a->mass * inv_r3;

            accel[i].x += fa * dx;
            accel[i].y += fa * dy;
            accel[i].z += fa * dz;
            accel[j].x -= fb * dx;
            accel[j].y -= fb * dy;
            accel[j].z -= fb * dz;
        }
    }

    // Symplectic (semi-implicit) Euler: velocity first, then position.
    for (int i = 0; i < sim->bodyCount; i++) {
        Body3D *b = &sim->bodies[i];
        if (!b->active) continue;

        b->velocity.x += accel[i].x * dt;
        b->velocity.y += accel[i].y * dt;
        b->velocity.z += accel[i].z * dt;
        b->pos.x += b->velocity.x * dt;
        b->pos.y += b->velocity.y * dt;
        b->pos.z += b->velocity.z * dt;
    }

    sim3d_collide(sim);
    sim3d_elements_update(sim);
}

void sim3d_set_rate(SimState3D *sim, double seconds_per_second) {
    if (!sim) return;
    sim->rate = seconds_per_second;
}

double sim3d_rate_to_slider(double seconds_per_second) {
    if (seconds_per_second <= WARP_MIN_SECONDS) return 0.0;
    double span = log10(WARP_MAX_SECONDS / WARP_MIN_SECONDS);
    double t = log10(seconds_per_second / WARP_MIN_SECONDS) / span;
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    return t;
}

double sim3d_slider_to_rate(double slider) {
    if (slider < 0.0) slider = 0.0;
    if (slider > 1.0) slider = 1.0;
    double span = log10(WARP_MAX_SECONDS / WARP_MIN_SECONDS);
    return WARP_MIN_SECONDS * pow(10.0, span * slider);
}

void sim3d_warp_to(SimState3D *sim, double target_seconds) {
    if (!sim) return;

    double dt = target_seconds - sim->elapsed;
    Body3D *sun = &sim->bodies[BODY_SUN];
    double mu = G * sun->mass;

    for (int i = BODY_MERCURY; i < sim->bodyCount; i++) {
        Body3D *b = &sim->bodies[i];
        if (!b->active) continue;
        Vec3d rel_pos = vec3d_sub(b->pos, sun->pos);
        Vec3d rel_vel = vec3d_sub(b->velocity, sun->velocity);

        Vec3d new_pos, new_vel;
        kepler3d_propagate(mu, rel_pos, rel_vel, dt, &new_pos, &new_vel);

        b->pos = vec3d_add(new_pos, sun->pos);
        b->velocity = vec3d_add(new_vel, sun->velocity);
    }

    sim->elapsed = target_seconds;
    sim3d_elements_update(sim);
    sim3d_sample_orbits(sim);
}

void sim3d_apply_escape_velocity(SimState3D *sim, int body_index) {
    if (!sim) return;
    if (body_index <= BODY_SUN || body_index >= sim->bodyCount) return;

    Body3D *b = &sim->bodies[body_index];
    Body3D *sun = &sim->bodies[BODY_SUN];

    double dx = b->pos.x - sun->pos.x;
    double dy = b->pos.y - sun->pos.y;
    double dz = b->pos.z - sun->pos.z;
    double r = sqrt(dx * dx + dy * dy + dz * dz);
    if (r <= 0.0) return;

    double speed = sqrt(2.0 * G * sun->mass / r);
    double cur = vec3d_len(b->velocity);
    if (cur <= 0.0) return;

    b->velocity = vec3d_scale(b->velocity, speed / cur);
    sim3d_elements_update(sim);
    sim3d_sample_orbits(sim);
}

// Merge two overlapping bodies into one. Mass and linear momentum are
// conserved, and the radius grows so the combined volume matches. The
// heavier body keeps its slot and identity; the lighter one is deactivated.
static void merge_bodies(SimState3D *sim, int keep, int gone) {
    Body3D *a = &sim->bodies[keep];
    Body3D *b = &sim->bodies[gone];

    double total_mass = a->mass + b->mass;
    if (total_mass <= 0.0) {
        b->active = false;
        return;
    }

    // The impact kinetic energy, measured before the velocities are mixed,
    // becomes heat: the merged body glows hotter for a while.
    Vec3d dv = vec3d_sub(a->velocity, b->velocity);
    double ke = 0.5 * b->mass * vec3d_len_sq(dv);

    // Centre of mass and the velocity that carries it.
    a->pos = vec3d_scale(vec3d_add(vec3d_scale(a->pos, a->mass),
                                    vec3d_scale(b->pos, b->mass)), 1.0 / total_mass);
    a->velocity = vec3d_scale(vec3d_add(vec3d_scale(a->velocity, a->mass),
                                        vec3d_scale(b->velocity, b->mass)), 1.0 / total_mass);

    // Combined volume, assuming both bodies keep their own density.
    a->mass = total_mass;
    double r3 = a->radius * a->radius * a->radius + b->radius * b->radius * b->radius;
    a->radius = cbrt(r3);

    // Spread the impact energy over the surface and add it to the
    // blackbody temperature.
    double area = 4.0 * M_PI * a->radius * a->radius;
    if (area > 0.0) {
        double t_kelvin = a->temperature + 273.15;
        double dT = ke / (area * STEFAN_BOLTZMANN * t_kelvin * t_kelvin * t_kelvin * t_kelvin);
        if (dT > 0.0 && dT < 1e6) a->heat += dT;
    }

    b->active = false;
    b->mass = 0.0;

    // The absorbed body's trail no longer belongs to anything.
    free(sim->orbitPoints[gone]);
    sim->orbitPoints[gone] = NULL;
    sim->orbitPointCount[gone] = 0;
}

// Resolve every overlapping pair of live bodies.
void sim3d_collide(SimState3D *sim) {
    if (!sim) return;

    for (int i = 0; i < sim->bodyCount; i++) {
        if (!sim->bodies[i].active) continue;

        for (int j = i + 1; j < sim->bodyCount; j++) {
            if (!sim->bodies[j].active) continue;

            Body3D *a = &sim->bodies[i];
            Body3D *b = &sim->bodies[j];

            double dx = b->pos.x - a->pos.x;
            double dy = b->pos.y - a->pos.y;
            double dz = b->pos.z - a->pos.z;
            double d = sqrt(dx * dx + dy * dy + dz * dz);

            double contact = a->radius + b->radius;
            if (d >= contact) continue;

            // The heavier body survives and takes the other one's mass.
            int keep = (a->mass >= b->mass) ? i : j;
            int gone = (keep == i) ? j : i;
            merge_bodies(sim, keep, gone);
        }
    }
}

int sim3d_add_body(SimState3D *sim, const char *name, double mass, double radius,
                   Vec3d pos, Vec3d velocity, Color color) {
    if (!sim) return -1;

    // Reuse a slot freed by a merge if there is one, otherwise append.
    int slot = -1;
    for (int i = 0; i < sim->bodyCount; i++) {
        if (!sim->bodies[i].active) { slot = i; break; }
    }
    if (slot < 0) {
        if (sim->bodyCount >= MAX_BODIES) return -1;
        slot = sim->bodyCount++;
    }

    Body3D *b = &sim->bodies[slot];
    memset(b, 0, sizeof(*b));

    b->active = true;
    b->name = name;
    b->mass = mass;
    b->radius = radius;
    b->pos = pos;
    b->velocity = velocity;
    b->color = color;

    // Sensible defaults for a body with no catalogue entry: rocky, with a
    // rotation period of a day and a tilt of zero.
    b->rotationPeriod = 86400.0;
    b->axialTilt = 0.0;
    b->inclination = 0.0;
    b->bondAlbedo = 0.3;
    b->temperature = 250.0;
    b->meanMolarMass = 0.028;
    b->texture.id = 0;

    sim->orbitPoints[slot] = NULL;
    sim->orbitPointCount[slot] = 0;

    sim3d_elements_update(sim);
    sim3d_sample_orbits(sim);
    return slot;
}

void sim3d_remove_body(SimState3D *sim, int index) {
    if (!sim || index < 0 || index >= sim->bodyCount) return;
    if (index == BODY_SUN) return;   // the Sun is not removable

    free(sim->orbitPoints[index]);
    sim->orbitPoints[index] = NULL;
    sim->orbitPointCount[index] = 0;

    // Shift the later bodies down so the list stays compact.
    for (int i = index; i < sim->bodyCount - 1; i++) {
        sim->bodies[i] = sim->bodies[i + 1];
        sim->orbitPoints[i] = sim->orbitPoints[i + 1];
        sim->orbitPointCount[i] = sim->orbitPointCount[i + 1];
        sim->orbitPoints[i + 1] = NULL;
        sim->orbitPointCount[i + 1] = 0;
    }
    sim->bodyCount--;

    // Clear the vacated slot, but leave it inactive with a valid name so
    // that any code reading a body does not hit a null pointer.
    Body3D *slot = &sim->bodies[sim->bodyCount];
    memset(slot, 0, sizeof(*slot));
    slot->active = false;
    slot->name = "";
}

void sim3d_elements_update(SimState3D *sim) {
    if (!sim) return;

    Body3D *sun = &sim->bodies[BODY_SUN];
    double mu_sun = G * sun->mass;

    for (int i = 0; i < sim->bodyCount; i++) {
        Body3D *b = &sim->bodies[i];

        b->density = (b->radius > 0.0)
            ? b->mass / ((4.0 / 3.0) * M_PI * b->radius * b->radius * b->radius) : 0.0;
        b->surfaceGravity = (b->radius > 0.0) ? G * b->mass / (b->radius * b->radius) : 0.0;
        b->gravitationalParameter = G * b->mass;
        b->escapeVelocityPlanet = (b->radius > 0.0)
            ? sqrt(2.0 * G * b->mass / b->radius) : 0.0;
        b->atmosphericScaleHeight = (b->surfaceGravity > 0.0 && b->meanMolarMass > 0.0)
            ? GAS_CONSTANT * b->temperature / (b->meanMolarMass * b->surfaceGravity) : 0.0;

        if (i == BODY_SUN) {
            b->r = 0.0;
            b->eccentricity = 0.0;
            b->semiMajorAxis = 0.0;
            b->semiMinorAxis = 0.0;
            b->perihelion = 0.0;
            b->aphelion = 0.0;
            b->orbitalPeriod = 0.0;
            b->specificOrbitalEnergy = 0.0;
            b->angularMomentum = 0.0;
            b->orbitalVelocity = 0.0;
            b->radialVelocity = 0.0;
            b->tangentialVelocity = 0.0;
            b->escapeVelocity = 0.0;
            b->hillSphereRadius = 0.0;
            b->sphereOfInfluenceRadius = 0.0;
            b->rocheLimit = 0.0;
            b->solarIrradiance = (b->radius > 0.0)
                ? LUMINOSITY_SUN / (4.0 * M_PI * b->radius * b->radius) : 0.0;
            b->blackBodyEquilibrium = b->temperature;
            continue;
        }

        Vec3d rel = vec3d_sub(b->pos, sun->pos);
        double r = vec3d_len(rel);
        b->r = r;

        double v_sq = vec3d_len_sq(b->velocity);
        b->orbitalVelocity = sqrt(v_sq);
        b->specificOrbitalEnergy = (v_sq / 2.0) - (mu_sun / r);
        b->angularMomentum = vec3d_len(vec3d_cross(rel, b->velocity));

        b->semiMajorAxis = (fabs(b->specificOrbitalEnergy) > 1e-14)
            ? -mu_sun / (2.0 * b->specificOrbitalEnergy) : 0.0;
        double h2 = b->angularMomentum * b->angularMomentum;
        double e_val = 1.0 + (2.0 * b->specificOrbitalEnergy * h2) / (mu_sun * mu_sun);
        b->eccentricity = sqrt(fmax(0.0, e_val));
        b->semiMinorAxis = (b->semiMajorAxis > 0.0)
            ? b->semiMajorAxis * sqrt(fmax(0.0, 1.0 - b->eccentricity * b->eccentricity)) : 0.0;
        b->perihelion = b->semiMajorAxis * (1.0 - b->eccentricity);
        b->aphelion = b->semiMajorAxis * (1.0 + b->eccentricity);
        b->orbitalPeriod = (b->semiMajorAxis > 0.0)
            ? 2.0 * M_PI * sqrt(b->semiMajorAxis * b->semiMajorAxis * b->semiMajorAxis / mu_sun) : 0.0;

        b->radialVelocity = (r > 0.0) ? vec3d_dot(rel, b->velocity) / r : 0.0;
        double vt_sq = v_sq - b->radialVelocity * b->radialVelocity;
        b->tangentialVelocity = (vt_sq > 0.0) ? sqrt(vt_sq) : 0.0;

        b->escapeVelocity = (r > 0.0) ? sqrt(2.0 * mu_sun / r) : 0.0;
        b->solarIrradiance = (r > 0.0) ? LUMINOSITY_SUN / (4.0 * M_PI * r * r) : 0.0;
        b->blackBodyEquilibrium = (b->bondAlbedo < 1.0 && b->solarIrradiance > 0.0)
            ? pow(b->solarIrradiance * (1.0 - b->bondAlbedo) / (4.0 * STEFAN_BOLTZMANN), 0.25) : 0.0;
        b->hillSphereRadius = (b->semiMajorAxis > 0.0)
            ? b->semiMajorAxis * cbrt(b->mass / (3.0 * sun->mass)) : 0.0;
        b->sphereOfInfluenceRadius = (b->semiMajorAxis > 0.0)
            ? b->semiMajorAxis * pow(b->mass / sun->mass, 0.4) : 0.0;
        b->rocheLimit = (b->density > 0.0)
            ? b->radius * ROCHE_LIMIT_CONSTANT * cbrt(sun->mass / b->mass) : 0.0;
    }
}

void sim3d_sample_orbits(SimState3D *sim) {
    if (!sim) return;

    Body3D *sun = &sim->bodies[BODY_SUN];
    double mu = G * sun->mass;

    for (int i = BODY_MERCURY; i < sim->bodyCount; i++) {
        Body3D *b = &sim->bodies[i];

        free(sim->orbitPoints[i]);
        sim->orbitPoints[i] = NULL;
        sim->orbitPointCount[i] = 0;

        if (!b->active) continue;

        Vec3d rel_pos = vec3d_sub(b->pos, sun->pos);
        Vec3d rel_vel = vec3d_sub(b->velocity, sun->velocity);

        Vec3d *buf = malloc(MAX_ORBIT_POINTS * sizeof(Vec3d));
        if (!buf) continue;

        int n = kepler3d_sample_orbit(mu, rel_pos, rel_vel, sim->orbitAccuracy,
                                      buf, MAX_ORBIT_POINTS);
        if (n <= 0) {
            free(buf);
            continue;
        }
        sim->orbitPoints[i] = buf;
        sim->orbitPointCount[i] = n;
    }
}

void sim3d_free_orbits(SimState3D *sim) {
    if (!sim) return;
    for (int i = 0; i < MAX_BODIES; i++) {
        free(sim->orbitPoints[i]);
        sim->orbitPoints[i] = NULL;
        sim->orbitPointCount[i] = 0;
    }
}
