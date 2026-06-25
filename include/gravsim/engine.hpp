#ifndef NBODY_GRAVITY_ENGINE_HPP
#define NBODY_GRAVITY_ENGINE_HPP

#include "gravsim/particles.hpp"
#include <string>

namespace gravsim {

class Engine {
public:
    Engine();
    ~Engine() = default;

    void initialize(size_t num_particles);
    void run(double dt);

private:
    void compute_forces();
    void integrate(double dt);

    std::string m_sim_name;
    ParticleSystem m_system;

    int m_selected_idx = -1;
    bool m_is_paused = false;
    float m_time_scale = 1.0f;
    bool m_show_trails = true;
    bool m_show_shadows = true;
    bool m_camera_focus = false;

    bool m_is_dragging = false;
    float m_drag_start_x = 0.0f;
    float m_drag_start_z = 0.0f;
};

} // namespace gravsim

#endif // NBODY_GRAVITY_ENGINE_HPP
