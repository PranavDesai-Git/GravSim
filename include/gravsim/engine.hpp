#ifndef NBODY_GRAVITY_ENGINE_HPP
#define NBODY_GRAVITY_ENGINE_HPP

#include <string>

namespace gravsim {

class Engine {
public:
  Engine();
  ~Engine() = default;

  void initialize();
  void run();

private:
  std::string m_sim_name;
};

}

#endif
