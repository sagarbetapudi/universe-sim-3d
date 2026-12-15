// Derived physical and orbital quantities.
#ifndef SE2D_ELEMENTS_H
#define SE2D_ELEMENTS_H

#include "../core/types.h"

double elements_mean_density(double mass, double radius);
double elements_surface_gravity(double mass, double radius);
double elements_gravitational_parameter(double mass);
double elements_escape_velocity_from_sun(double sun_mass, double r);
double elements_escape_velocity_from_surface(double mass, double radius);
double elements_specific_orbital_energy(double v_sq, double mu_sun, double r);
double elements_angular_momentum(Vec2d pos, Vec2d vel);
double elements_semi_major_axis(double mu_sun, double energy);
double elements_eccentricity(double energy, double h, double mu_sun);
double elements_semi_minor_axis(double a, double e);
double elements_perihelion(double a, double e);
double elements_aphelion(double a, double e);
double elements_orbital_period(double a, double mu_sun);
double elements_radial_velocity(Vec2d pos, Vec2d vel, double r);
double elements_tangential_velocity(Vec2d pos, Vec2d vel, double r);
double elements_solar_irradiance(double r);
double elements_blackbody_equilibrium(double r, double albedo);
double elements_hill_sphere(double a, double mass, double sun_mass);
double elements_sphere_of_influence(double a, double mass, double sun_mass);
double elements_roche_limit(double sun_radius, double sun_density, double planet_density);
double elements_atmospheric_scale_height(double temperature, double molar_mass, double gravity);

#endif
