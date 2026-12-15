// The catalogue of celestial bodies and their initial states.
#ifndef SE2D_BODIES_H
#define SE2D_BODIES_H

#include "../core/types.h"

// Populate sim->bodies with the Sun, eight planets and Pluto, using
// NASA/JPL Solar System Dynamics and NSSDCA Planetary Fact Sheet values
// in the J2000 orientation.
void bodies_load(SimState *sim);

// Reset a body's position and velocity to its catalogue initial state.
void bodies_reset_state(Body *body);

#endif
