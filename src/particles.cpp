#include "gravsim/particles.hpp"

namespace gravsim {

void ParticleSystem::resize(size_t num_particles) {
    x.resize(num_particles, 0.0);
    y.resize(num_particles, 0.0);
    z.resize(num_particles, 0.0);
    vx.resize(num_particles, 0.0);
    vy.resize(num_particles, 0.0);
    vz.resize(num_particles, 0.0);
    ax.resize(num_particles, 0.0);
    ay.resize(num_particles, 0.0);
    az.resize(num_particles, 0.0);
    mass.resize(num_particles, 1.0);
    trails.resize(num_particles);
}

void ParticleSystem::clear_accelerations() {
    std::fill(ax.begin(), ax.end(), 0.0);
    std::fill(ay.begin(), ay.end(), 0.0);
    std::fill(az.begin(), az.end(), 0.0);
}

void ParticleSystem::append(double x_val, double y_val, double z_val, 
                            double vx_val, double vy_val, double vz_val, 
                            double mass_val) {
    x.push_back(x_val);
    y.push_back(y_val);
    z.push_back(z_val);
    vx.push_back(vx_val);
    vy.push_back(vy_val);
    vz.push_back(vz_val);
    ax.push_back(0.0);
    ay.push_back(0.0);
    az.push_back(0.0);
    mass.push_back(mass_val);
    trails.push_back(std::vector<TracePoint>());
}

} // namespace gravsim
