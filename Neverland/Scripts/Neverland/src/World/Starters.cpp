#include "World/Starters.hpp"

#include "World/StarterPlan.hpp"

namespace nl::Starters {

const char *name(Starter starter) {
    switch (starter) {
        case Starter::Empty: return "Meadow";
        case Starter::Cottage: return "Cottage";
        case Starter::Acropolis: return "Acropolis";
        case Starter::Chapel: return "Chapel";
        case Starter::Cathedral: return "Golden Domes";
        case Starter::Villa: return "Villa";
    }
    return "Island";
}

bool spawn(Starter starter, glm::vec3 &feet, float &yaw) {
    yaw = 0.f;
    switch (starter) {
        case Starter::Acropolis: feet = acropolisSpawn(); return true;
        case Starter::Chapel: feet = chapelSpawn(); return true;
        case Starter::Cathedral: feet = cathedralSpawn(); return true;
        case Starter::Villa: feet = villaSpawn(); return true;
        case Starter::Empty:
        case Starter::Cottage: break;
    }
    return false;
}

std::vector<CellEdit> edits(Starter starter) {
    Plan plan;
    switch (starter) {
        case Starter::Empty: break;
        case Starter::Cottage: cottage(plan); break;
        case Starter::Acropolis: acropolis(plan); break;
        case Starter::Chapel: chapel(plan); break;
        case Starter::Cathedral: cathedral(plan); break;
        case Starter::Villa: villa(plan); break;
    }
    return plan.take();
}

} // namespace nl::Starters
