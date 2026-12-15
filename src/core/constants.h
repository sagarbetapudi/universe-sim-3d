// Physical constants and screen geometry.
// All SI units unless noted: metres, kilograms, seconds.
#ifndef SE2D_CONSTANTS_H
#define SE2D_CONSTANTS_H

#define SCREEN_W 1800
#define SCREEN_H 900
#define SCREEN_HALF_X (SCREEN_W / 2)
#define SCREEN_HALF_Y (SCREEN_H / 2)

#define AU 1.496e+11            // astronomical unit, metres
#define G 6.6743e-11            // gravitational constant, m^3 kg^-1 s^-2
#define LUMINOSITY_SUN 3.828e26 // W
#define STEFAN_BOLTZMANN 5.670374e-8 // W m^-2 K^-4
#define GAS_CONSTANT 8.314      // J mol^-1 K^-1
#define ROCHE_LIMIT_CONSTANT 2.44 // fluid-body Roche limit coefficient

#define TARGET_FPS 100
#define BODY_COUNT 10           // Sun + 8 planets + Pluto

// Maximum number of bodies the simulation can hold. The catalogue fills the
// first BODY_COUNT slots; spawned bodies take the rest.
#define MAX_BODIES 64

// Plummer softening length. Gravity is computed as if the bodies were
// spread over this length, which keeps the acceleration finite when two
// bodies pass through each other. Small enough not to disturb orbits, large
// enough to prevent a division by zero.
#define SOFTENING_LENGTH 1.0e6   // metres, about the radius of Jupiter

// Simulation epoch: 2000-01-01 TDB expressed as seconds past a fixed offset.
// SECONDS_1000_YEARS is the length of the simulated span in seconds.
#define SIM_EPOCH_SECONDS 6696000.0
#define SECONDS_1000_YEARS (1000.0 * 365.25 * 24.0 * 60.0 * 60.0)

// Warp limits: seconds of simulation per second of wall clock, per direction.
#define WARP_MAX_SECONDS 315576000.0 // 10 Julian years

// Initial zoom: the full Neptune orbit spans ~30 AU, so a scale of 1e-9
// px per metre puts Neptune near the window edge.
#define ZOOM_INITIAL 1e-9
#define ZOOM_MIN 1e-9
#define ZOOM_MAX 1e-3

#endif
