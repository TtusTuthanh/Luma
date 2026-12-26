#include "app/mode_factory.h"

#include "simulation/aurora.h"
#include "simulation/fluid_waves.h"
#include "simulation/geometric_orbit.h"
#include "simulation/particle_field.h"

namespace luma::app {

std::unique_ptr<simulation::Mode> create_mode(ModeId id) {
    switch (id) {
        case ModeId::particle_field:
            return std::make_unique<simulation::ParticleField>();
        case ModeId::fluid_waves:
            return std::make_unique<simulation::FluidWaves>();
        case ModeId::aurora:
            return std::make_unique<simulation::Aurora>();
        case ModeId::geometric_orbit:
            return std::make_unique<simulation::GeometricOrbit>();
    }
    return nullptr;
}

}  // namespace luma::app