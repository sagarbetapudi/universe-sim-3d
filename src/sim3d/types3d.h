// 3D simulation state. Mirrors the 2D types but uses Vec3d, so the 2D app
// is untouched.
#ifndef SE2D_TYPES3D_H
#define SE2D_TYPES3D_H

#include "../core/types.h"

typedef struct {
    Vec3d pos;      // world position, metres
    Vec3d velocity; // world velocity, m/s
    double mass;    // kg
    double radius;  // m

    double initialDistance;        // m
    double initialAngle;           // degrees, in the ecliptic plane
    double initialRadialVelocity;  // m/s
    double initialTangentialVelocity; // m/s
    double averageDistance;        // m
    double rotationPeriod;         // s, negative = retrograde
    double axialTilt;              // degrees
    double inclination;            // degrees, orbit plane tilt from ecliptic
    double bondAlbedo;
    double temperature;            // K
    double meanMolarMass;          // kg/mol

    // Derived quantities, refreshed by sim3d_elements_update().
    double density;
    double surfaceGravity;
    double gravitationalParameter;
    double specificOrbitalEnergy;
    double angularMomentum; // magnitude of h = r x v
    double semiMajorAxis;
    double semiMinorAxis;
    double eccentricity;
    double perihelion;
    double aphelion;
    double orbitalPeriod;
    double orbitalVelocity;
    double radialVelocity;
    double tangentialVelocity;
    double r;             // distance from the Sun, m
    double escapeVelocity;      // from the Sun at r, m/s
    double escapeVelocityPlanet; // from the planet's surface, m/s
    double solarIrradiance;      // W/m^2
    double blackBodyEquilibrium; // K
    double hillSphereRadius;     // m
    double sphereOfInfluenceRadius; // m
    double rocheLimit;           // m
    double atmosphericScaleHeight; // m

    // Rendering state.
    Vector3 drawPos;    // world position scaled by the camera zoom
    float drawRadius;   // on-screen radius in world units (scaled at draw time)

    bool active;       // false once merged into another body
    bool isStar;       // emits light, can host planets
    double heat;       // extra surface temperature from an impact, K

    const char *name;
    Color color;
    Texture2D texture;
} Body3D;

typedef struct {
    Body3D bodies[MAX_BODIES];
    int bodyCount;       // how many slots are in use
    double rate;           // simulated seconds per second of wall clock (signed)
    double elapsed;        // simulated seconds since epoch
    bool running;
    bool planetRotation;
    bool showOrbits;
    bool showGrid;
    double orbitAccuracy;  // radians per orbit sample
    double minRadius;      // minimum sphere radius in world units

    // Sampled orbit trails, heap-allocated per body, capped.
    Vec3d *orbitPoints[MAX_BODIES];
    int orbitPointCount[MAX_BODIES];
} SimState3D;

#endif
