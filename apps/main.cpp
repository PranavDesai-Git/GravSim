#include <gravsim/engine.hpp>

int main() {
    gravsim::Engine sim;
    sim.initialize(0);
    sim.run(0.016);
    return 0;
}
