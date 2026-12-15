// Catalogue data for the Sun, the eight planets and Pluto.
//
// Physical constants and orbital elements are from the NASA NSSDCA
// Planetary Fact Sheets and NASA/JPL Solar System Dynamics, in the J2000
// orientation. Initial positions and velocities are heliocentric ecliptic
// values for the J2000 epoch.
//
// Columns: name, mass (kg), radius (m), initial distance (m), initial
// angle (deg), radial velocity (m/s), tangential velocity (m/s), average
// distance (m), rotation period (s), axial tilt (deg), inclination (deg),
// bond albedo, mean temperature (K), mean molar mass (kg/mol), r, g, b.
#ifndef SE2D_BODIES_DATA_H
#define SE2D_BODIES_DATA_H

typedef struct {
    const char *name;
    double mass;
    double radius;
    double initialDistance;
    double initialAngle;
    double initialRadialVelocity;
    double initialTangentialVelocity;
    double averageDistance;
    double rotationPeriod;
    double axialTilt;
    double inclination;
    double bondAlbedo;
    double temperature;
    double meanMolarMass;
    unsigned char r, g, b;
} BodyData;

// Indexed by BodyType. The Sun's distance and velocity entries are zero.
static const BodyData BODY_DATA[BODY_TYPE_COUNT] = {
    { // BODY_SUN
        "Sun", 1.9891e30, 695700000.0, 0.0, 0.0, 0.0, 0.0, 0.0,
        2192832.0, 7.25, 0.0, 1.0, 5778.0, 0.00061,
        255, 200, 40
    },
    { // BODY_MERCURY
        "Mercury", 3.301e23, 2439700.0, 0.4625487839 * 1.496e+11, 242.262457,
        2626.381, 39206.980, 5.7909e10,
        5067031.68, 0.034, 7.0, 0.088, 440.0, 0.04,
        150, 150, 145
    },
    { // BODY_VENUS
        "Venus", 4.867e24, 6051800.0, 0.7273695869 * 1.496e+11, 277.021284,
        134.257, 34825.559, 1.0821e11,
        -20996755.2, 177.36, 3.39, 0.76, 737.0, 0.435,
        205, 190, 150
    },
    { // BODY_EARTH
        "Earth", 5.97219e24, 6371000.0, 0.9833266688 * 1.496e+11, 100.209657,
        31.140, 30273.737, 1.49598e11,
        86164.100352, 23.44, 0.0, 0.306, 288.0, 0.02897,
        70, 120, 180
    },
    { // BODY_MARS
        "Mars", 6.417e23, 3389500.0, 1.4286940851 * 1.496e+11, 283.796552,
        -1792.521, 25621.042, 2.2794e11,
        88642.664064, 25.19, 1.85, 0.25, 210.0, 0.0434,
        190, 85, 55
    },
    { // BODY_JUPITER
        "Jupiter", 1.89813e27, 71488000.0, 5.2118937552 * 1.496e+11, 108.967359,
        627.707, 13026.749, 7.7857e11,
        35729.856, 3.13, 1.30, 0.503, 165.0, 0.0023,
        205, 135, 75
    },
    { // BODY_SATURN
        "Saturn", 5.68e26, 58232000.0, 9.5185403152 * 1.496e+11, 1.552905,
        535.040, 9653.393, 1.4335e12,
        38362.464, 26.73, 2.49, 0.342, 134.0, 0.0023,
        185, 195, 145
    },
    { // BODY_URANUS
        "Uranus", 8.681e25, 25362000.0, 19.4901325026 * 1.496e+11, 59.539656,
        -305.873, 6703.608, 2.8725e12,
        -62063.712, 97.77, 0.77, 0.3, 76.0, 0.0026,
        120, 190, 200
    },
    { // BODY_NEPTUNE
        "Neptune", 1.024092e26, 24622000.0, 29.8848069319 * 1.496e+11, 0.995247,
        -44.348, 5468.412, 4.4951e12,
        57996.0, 28.32, 1.77, 0.29, 72.0, 0.0026,
        60, 100, 190
    },
    { // BODY_PLUTO
        "Pluto", 1.3025e22, 1188300.0, 30.23085 * 1.496e+11, 302.961158,
        518.15, 5996.03, 5.9064e12,
        -551854.08, 122.53, 17.14, 0.6, 44.0, 0.028,
        170, 160, 145
    },
};

#endif
