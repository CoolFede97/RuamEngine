#include "Collision.h"
#include "BoxCollider.h"
#include "Collider.h"
#include "Rigidbody.h"
#include "SphereCollider.h"
#include "Transform.h"
#include "glm/geometric.hpp"
#include <stdexcept>

namespace RuamEngine
{
    bool CheckOverlap(Collider* a, Collider* b, glm::vec3& outNormal, float& outPenetration)
    {
        if (a->m_type == ColliderType::aabb && b->m_type == ColliderType::aabb)
        {
            return CheckBoxBoxOverlap(static_cast<BoxCollider*>(a), static_cast<BoxCollider*>(b), outNormal, outPenetration);
        }
        if (a->m_type == ColliderType::aabb && b->m_type == ColliderType::aabb)
        {
            return CheckSphereSphereOverlap(static_cast<SphereCollider*>(a), static_cast<SphereCollider*>(b), outNormal, outPenetration);
        }
        if (a->m_type == ColliderType::sphere && b->m_type == ColliderType::aabb)
        {
            return CheckSphereBoxOverlap(static_cast<SphereCollider*>(a), static_cast<BoxCollider*>(b), outNormal, outPenetration);
        }
        if (a->m_type == ColliderType::aabb && b->m_type == ColliderType::sphere)
        {
            bool overlap = CheckSphereBoxOverlap(static_cast<SphereCollider*>(b), static_cast<BoxCollider*>(a), outNormal, outPenetration);
            outNormal = -outNormal;
            return overlap;
        }
        std::cout << "Error: CheckOverlap can't match both colliders with a function!\n";
        return false;
    };

    bool CheckSphereSphereOverlap(SphereCollider* sphereA, SphereCollider* sphereB, glm::vec3& outNormal, float& outPenetration)
    {
        glm::vec3 sphereAPos = sphereA->transform()->position() + sphereA->m_center;
        glm::vec3 sphereBPos = sphereB->transform()->position() + sphereB->m_center;
        float distance = glm::length(sphereBPos - sphereAPos);
        outPenetration = sphereA->m_radius + sphereB->m_radius - distance;
        outNormal = glm::normalize(sphereBPos - sphereAPos);
        return distance < sphereA->m_radius + sphereB->m_radius;
    }
    bool CheckBoxBoxOverlap(BoxCollider* boxA, BoxCollider* boxB, glm::vec3& outNormal, float& outPenetration)
    {
        if (!boxA) {std::cerr << "Error: boxA is nullptr in a call to function CheckAABBOverlap\n"; return false;}
        if (!boxB) {std::cerr << "Error: boxB is nullptr in a call to function CheckAABBOverlap\n"; return false;}

        glm::vec3 posA = boxA->transform()->position() + boxA->m_center;
        glm::vec3 posB = boxB->transform()->position() + boxB->m_center;
        glm::vec3 delta = posB - posA;

        glm::vec3 scaleA = boxA->transform()->scale();
        glm::vec3 halfSizeA = boxA->m_halfSize * scaleA;
        glm::vec3 scaleB = boxB->transform()->scale();
        glm::vec3 halfSizeB = boxB->m_halfSize * scaleB;

        float overlapX = (halfSizeA.x + halfSizeB.x) - std::abs(delta.x);
        float overlapY = (halfSizeA.y + halfSizeB.y) - std::abs(delta.y);
        float overlapZ = (halfSizeA.z + halfSizeB.z) - std::abs(delta.z);

        if (overlapX<=0 || overlapY<=0 || overlapZ <= 0) return false;

        if (overlapX < overlapY && overlapX < overlapZ)
        {
            outPenetration = overlapX;
            outNormal = glm::vec3(delta.x >= 0 ? 1 : -1, 0, 0);
        }
        else if (overlapY < overlapZ)
        {
            outPenetration = overlapY;
            outNormal = glm::vec3(0, delta.y >= 0 ? 1 : -1, 0);
        }
        else
        {
            outPenetration = overlapZ;
            outNormal = glm::vec3(0, 0, delta.z >= 0 ? 1 : -1);
        }

        return true;
    }

    bool CheckSphereBoxOverlap(SphereCollider* sphere, BoxCollider* box, glm::vec3& outNormal, float& outPenetration)
    {
        glm::vec3 spherePos = sphere->transform()->globalPosition() + sphere->m_center;
        glm::vec3 boxPos = box->transform()->globalPosition() + box->m_center;
        glm::vec3 boxHalfSize = box->m_halfSize * box->transform()->globalScale();
        float nearestX = std::clamp(spherePos.x, boxPos.x - boxHalfSize.x, boxPos.x + boxHalfSize.x);
        float nearestY = std::clamp(spherePos.y, boxPos.y - boxHalfSize.y, boxPos.y + boxHalfSize.y);
        float nearestZ = std::clamp(spherePos.z, boxPos.z - boxHalfSize.z, boxPos.z + boxHalfSize.z);

        glm::vec3 nearestPoint = glm::vec3(nearestX, nearestY, nearestZ);

        glm::vec3 sphereScale = sphere->transform()->globalScale();
        float sphereAbsoluteRadius = sphere->m_radius * std::max(std::max(sphereScale.x, sphereScale.y), sphereScale.z);

        float sphereNearestPointDistance = glm::length(spherePos - nearestPoint);
        if (sphereNearestPointDistance < sphereAbsoluteRadius)
        {
            outNormal = glm::normalize(nearestPoint - spherePos);
            float boxNearestPointDistance = glm::length(boxPos - nearestPoint);
            float sphereBoxDistance = glm::length(spherePos - boxPos);
            outPenetration = sphereAbsoluteRadius - sphereNearestPointDistance;
            return true;
        }
        return false;
    }

    void ResolveCollision(Collision& col)
    {
        Collider* a = col.a;
        Collider* b = col.b;

        if (a->m_trigger || b->m_trigger) return;

        Rigidbody* rbA = a->getComponent<Rigidbody>();
        Rigidbody* rbB = b->getComponent<Rigidbody>();

        float invMassA = rbA ? 1 / rbA->m_mass : 0;
        float invMassB = rbB ? 1 / rbB->m_mass : 0;
        float invMassSum = invMassA + invMassB;

        if (invMassSum<=0) return;

        glm::vec3 correction = col.normal * col.penetration;

        float aInfluence= invMassA / invMassSum;
        float bInfluence = invMassB / invMassSum;

        a->transform()->translate(-correction * aInfluence);
        b->transform()->translate(correction * bInfluence);

        glm::vec3 deltaVelocity = (rbB ? rbB->m_velocity : glm::vec3(0,0,0)) - (rbA ? rbA->m_velocity : glm::vec3(0,0,0));
        float velAlongNormal = glm::dot(deltaVelocity, col.normal);

        if (velAlongNormal>0) return;

        float bounciness = ((rbA ? rbA->m_bounciness : 0) + (rbB ? rbB->m_bounciness : 0)) / 2;
        float force = (1 + bounciness) * velAlongNormal;

        if (rbA) rbA->m_velocity += force * col.normal * aInfluence;
        if (rbB) rbB->m_velocity -= force * col.normal * bInfluence;
    }
}
