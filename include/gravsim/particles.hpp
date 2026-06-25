#ifndef NBODY_GRAVITY_PARTICLES_HPP
#define NBODY_GRAVITY_PARTICLES_HPP

#include <vector>
#include <cstddef>

struct TracePoint {
    float x, y, z;
};

namespace gravsim {

class ParticleSystem {
public:
    ParticleSystem() = default;
    ~ParticleSystem() = default;

    void resize(size_t num_particles);
    void clear_accelerations();
    void append(double x_val, double y_val, double z_val, 
                double vx_val, double vy_val, double vz_val, 
                double mass_val);

    [[nodiscard]] size_t size() const { return x.size(); }

    std::vector<double> x, y, z;
    std::vector<double> vx, vy, vz;
    std::vector<double> ax, ay, az;
    std::vector<double> mass;

    std::vector<std::vector<TracePoint>> trails;
    const size_t MAX_TRAIL_SIZE = 100;
};

} // namespace gravsim

#endif // NBODY_GRAVITY_PARTICLES_HPP
