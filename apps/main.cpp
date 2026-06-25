#include <gravsim/engine.hpp>
#include <iostream>

int main() {
  std::cout << "[Main] Starting application.\n";

  gravsim::Engine sim;
  sim.initialize();
  sim.run();

  std::cout << "[Main] Application finished cleanly.\n";
  return 0;
}
