#include "gravsim/engine.hpp"
#include <iostream>

namespace gravsim {

Engine::Engine() : m_sim_name("N-Body Gravity Sim v1.0") {}

void Engine::initialize() {
  std::cout << "[Engine] Initializing " << m_sim_name << "...\n";
}

void Engine::run() { std::cout << "[Engine] Running main physics loop...\n"; }

}
