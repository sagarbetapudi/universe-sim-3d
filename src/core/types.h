// Shared value types for the simulation, renderer and UI.
#ifndef SE2D_TYPES_H
#define SE2D_TYPES_H

#include <stdbool.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <raylib.h>

#include "constants.h"

// ---------------------------------------------------------------------------
// Vector
// ---------------------------------------------------------------------------

typedef struct {
    double x;
    double y;
} Vec2d;

static inline Vec2d vec2d(double x, double y) { return (Vec2d){x, y}; }

static inline Vec2d vec2d_add(Vec2d a, Vec2d b) { return vec2d(a.x + b.x, a.y + b.y); }
static inline Vec2d vec2d_sub(Vec2d a, Vec2d b) { return vec2d(a.x - b.x, a.y - b.y); }
static inline Vec2d vec2d_scale(Vec2d a, double s) { return vec2d(a.x * s, a.y * s); }
static inline double vec2d_dot(Vec2d a, Vec2d b) { return a.x * b.x + a.y * b.y; }
static inline double vec2d_cross(Vec2d a, Vec2d b) { return a.x * b.y - a.y * b.x; }
static inline double vec2d_len(Vec2d a) { return sqrt(a.x * a.x + a.y * a.y); }
static inline double vec2d_len_sq(Vec2d a) { return a.x * a.x + a.y * a.y; }

typedef struct {
    double x;
    double y;
    double z;
} Vec3d;

static inline Vec3d vec3d(double x, double y, double z) { return (Vec3d){x, y, z}; }

static inline Vec3d vec3d_add(Vec3d a, Vec3d b) { return vec3d(a.x + b.x, a.y + b.y, a.z + b.z); }
static inline Vec3d vec3d_sub(Vec3d a, Vec3d b) { return vec3d(a.x - b.x, a.y - b.y, a.z - b.z); }
static inline Vec3d vec3d_scale(Vec3d a, double s) { return vec3d(a.x * s, a.y * s, a.z * s); }
static inline double vec3d_dot(Vec3d a, Vec3d b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static inline Vec3d vec3d_cross(Vec3d a, Vec3d b) {
    return vec3d(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
}
static inline double vec3d_len(Vec3d a) { return sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
static inline double vec3d_len_sq(Vec3d a) { return a.x * a.x + a.y * a.y + a.z * a.z; }

// Rotate v around unit axis k by angle radians (Rodrigues' formula).
static inline Vec3d vec3d_rotate(Vec3d v, Vec3d k, double angle) {
    double c = cos(angle);
    double s = sin(angle);
    Vec3d term1 = vec3d_scale(v, c);
    Vec3d term2 = vec3d_scale(vec3d_cross(k, v), s);
    Vec3d term3 = vec3d_scale(k, vec3d_dot(k, v) * (1.0 - c));
    return vec3d_add(vec3d_add(term1, term2), term3);
}

// ---------------------------------------------------------------------------
// Celestial body
// ---------------------------------------------------------------------------

typedef enum {
    BODY_SUN = 0,
    BODY_MERCURY,
    BODY_VENUS,
    BODY_EARTH,
    BODY_MARS,
    BODY_JUPITER,
    BODY_SATURN,
    BODY_URANUS,
    BODY_NEPTUNE,
    BODY_PLUTO,
    BODY_TYPE_COUNT
} BodyType;

typedef struct {
    Vec2d pos;      // world position, metres
    Vec2d velocity; // world velocity, m/s
    double mass;    // kg
    double radius;  // m

    double initialDistance;        // m
    double initialAngle;           // degrees
    double initialRadialVelocity;  // m/s
    double initialTangentialVelocity; // m/s
    double averageDistance;        // m
    double rotationPeriod;         // s, negative = retrograde
    double axialTilt;              // degrees
    double inclination;            // degrees
    double bondAlbedo;             // dimensionless
    double temperature;            // K, mean surface
    double meanMolarMass;          // kg/mol

    // Derived quantities, refreshed by elements_update().
    double density;
    double surfaceGravity;
    double gravitationalParameter;
    double specificOrbitalEnergy;
    double angularMomentum;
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
    Vec2d drawPos;
    double drawRadius;

    const char *name;
    Color color;
    Texture2D texture;
} Body;

// ---------------------------------------------------------------------------
// Camera
// ---------------------------------------------------------------------------

// Named to avoid colliding with raylib's own Camera / CameraMode types.
typedef enum {
    VIEW_FREE = 0,
    VIEW_FOLLOW,
    VIEW_ZOOM_OUT,
} ViewMode;

typedef struct {
    double zoom;       // pixels per metre
    Vec2d offset;      // world-space pan offset, metres
    ViewMode mode;
    int target;        // body index the camera is moving to, -1 for none
    bool moving;
    bool started;
    double drawRadius; // radius the camera is zooming the target to
} View;

// ---------------------------------------------------------------------------
// Simulation state
// ---------------------------------------------------------------------------

typedef struct {
    Body bodies[BODY_COUNT];
    double dt;             // simulated seconds per frame (signed)
    double elapsed;        // simulated seconds since epoch
    double wallClock;      // real seconds since epoch
    bool running;
    bool liveMode;         // pinned to wall clock
    bool planetRotation;
    bool showOrbits;
    double orbitAccuracy;  // radians per sample, the "epsilon" slider
    double minRadius;      // px, minimum on-screen body radius
    int64_t frame;
} SimState;

// ---------------------------------------------------------------------------
// UI widgets
// ---------------------------------------------------------------------------

typedef struct {
    Rectangle rect;
    const char *label;
    Color fill;
    Color border;
    bool on;
    int fontSize;
    float roundness;
    Vector2 textOffset;
} Button;

typedef struct {
    Rectangle track;
    Rectangle fill;
    const char *label;
    double *value;
    double min;
    double max;
    bool logarithmic;
    float radius;
    Vector2 labelPos;
    float labelGap;
} Slider;

// Which of the four info tabs is active.
typedef enum {
    INFO_TAB_ORBITAL = 0,
    INFO_TAB_PHYSICAL,
    INFO_TAB_ATMOSPHERIC,
    INFO_TAB_DERIVED,
    INFO_TAB_COUNT
} InfoTab;

typedef enum {
    PANEL_NONE = 0,
    PANEL_OPTIONS,
    PANEL_CALENDAR,
    PANEL_PICKER,
    PANEL_BIG_PUSH,
} PanelId;

// Which simulation time the user is editing in the calendar.
typedef struct {
    int64_t selected;  // unix seconds
    int64_t target;    // unix seconds the jump button applies
} CalendarState;

#endif
