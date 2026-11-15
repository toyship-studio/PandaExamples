#include "Ground.h"

#include "Math/Vec.h"

// How far under the marble a floor still counts.
static const float REACH = 0.12f;

void ground_look(Ground *ground, BBEntityHandle marble, float radius, float step) {
    const BBVec3 position = bamboo_transform_component_api_get_position(marble);
    const BBVec3 down = vec_scale(UP, -1);
    BBPhysics3DAPIRaycastHit hit;
    ground->touches = bamboo_physics3d_api_raycast(position, down, radius + REACH, &hit, marble);
    ground->left = ground->touches ? 0 : ground->left + step;
}
