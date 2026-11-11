#pragma once

#include "Collision.h"
#include "Rigidbody.h"
#include "Collider.h"

#include <vector>
#include <set>

namespace RuamEngine
{
    using colliderPairKey = std::pair<Collider*, Collider*>;
    class PhysicsManager
    {
        static std::vector<Collider*> s_colliders;
        static std::map<colliderPairKey, Collision> s_previousCollisions;
    public:
        static void AddCollider(Collider* collider);
        static void RemoveCollider(Collider* collider);

        static void Update();
    };
}
