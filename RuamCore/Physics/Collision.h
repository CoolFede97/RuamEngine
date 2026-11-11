#pragma once

#include "BoxCollider.h"
#include "Rigidbody.h"
#include "SphereCollider.h"
#include "glm/glm.hpp"

namespace RuamEngine
{
    struct Collision
    {
        Collider* a;
        Collider* b;
        glm::vec3 normal;
        float penetration;
    };

    struct CollisionInfo // Used as parameter for OnCollisionX functions
    {
        Collider* other;
        glm::vec3 normal;
        float penetration;
    };

    bool CheckOverlap(Collider* a, Collider* b, glm::vec3& outNormal, float& outPenetration);
    bool CheckSphereSphereOverlap(SphereCollider* sphereA, SphereCollider* sphereB, glm::vec3& outNormal, float& outPenetration);
    bool CheckBoxBoxOverlap(BoxCollider* boxA, BoxCollider* boxB, glm::vec3& outNormal, float& outPenetration);
    bool CheckSphereBoxOverlap(SphereCollider* sphere, BoxCollider* box, glm::vec3& outNormal, float& outPenetration);
    void ResolveCollision(Collision& col);
}
