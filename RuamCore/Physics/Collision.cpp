#include "Collision.h"
#include "BoxCollider.h"
#include "Collider.h"
#include "Conversions.h"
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

    // Code made by claude
    bool CheckBoxBoxOverlap(BoxCollider* boxA, BoxCollider* boxB, glm::vec3& outNormal, float& outPenetration)
    {
        if (!boxA || !boxB) { std::cerr << "Error: null box in CheckBoxBoxOverlap\n"; return false; }

        glm::mat3 RA = glm::mat3(vec3ToQuat(boxA->transform()->globalRotation()));
        glm::mat3 RB = glm::mat3(vec3ToQuat(boxB->transform()->globalRotation()));

        glm::vec3 scaleA = boxA->transform()->globalScale();
        glm::vec3 scaleB = boxB->transform()->globalScale();

        glm::vec3 eA = boxA->m_halfSize * scaleA;
        glm::vec3 eB = boxB->m_halfSize * scaleB;

        glm::vec3 posA = boxA->transform()->globalPosition() + RA * (boxA->m_center * scaleA);
        glm::vec3 posB = boxB->transform()->globalPosition() + RB * (boxB->m_center * scaleB);
        glm::vec3 delta = posB - posA;

        glm::vec3 axesA[3] = { RA[0], RA[1], RA[2] };
        glm::vec3 axesB[3] = { RB[0], RB[1], RB[2] };

        float minOverlap = std::numeric_limits<float>::max();
        glm::vec3 bestAxis(0.0f);

        auto testAxis = [&](glm::vec3 axis) -> bool
        {
            float len2 = glm::dot(axis, axis);
            if (len2 < 1e-6f) return true;
            axis /= std::sqrt(len2);

            float rA = 0.0f, rB = 0.0f;
            for (int i = 0; i < 3; i++)
            {
                rA += eA[i] * std::abs(glm::dot(axis, axesA[i]));
                rB += eB[i] * std::abs(glm::dot(axis, axesB[i]));
            }

            float dist = glm::dot(delta, axis);
            float overlap = rA + rB - std::abs(dist);
            if (overlap <= 0.0f) return false;

            if (overlap < minOverlap)
            {
                minOverlap = overlap;
                bestAxis = dist >= 0.0f ? axis : -axis;
            }
            return true;
        };

        for (int i = 0; i < 3; i++) if (!testAxis(axesA[i])) return false;
        for (int i = 0; i < 3; i++) if (!testAxis(axesB[i])) return false;
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < 3; j++)
                if (!testAxis(glm::cross(axesA[i], axesB[j]))) return false;

        outPenetration = minOverlap;
        outNormal = bestAxis;
        return true;
    }

    // Code made by claude
    bool CheckSphereBoxOverlap(SphereCollider* sphere, BoxCollider* box, glm::vec3& outNormal, float& outPenetration)
    {
        if (!sphere || !box) { std::cerr << "Error: null collider in CheckSphereBoxOverlap\n"; return false; }

        glm::mat3 RS = glm::mat3(vec3ToQuat(sphere->transform()->globalRotation()));
        glm::mat3 RB = glm::mat3(vec3ToQuat(box->transform()->globalRotation()));

        glm::vec3 sphereScale = sphere->transform()->globalScale();
        glm::vec3 boxScale    = box->transform()->globalScale();

        glm::vec3 spherePos = sphere->transform()->globalPosition() + RS * (sphere->m_center * sphereScale);
        glm::vec3 boxPos    = box->transform()->globalPosition()    + RB * (box->m_center * boxScale);
        glm::vec3 boxHalf   = box->m_halfSize * boxScale;

        float radius = sphere->m_radius * std::max({sphereScale.x, sphereScale.y, sphereScale.z});

        glm::vec3 local = glm::transpose(RB) * (spherePos - boxPos);

        glm::vec3 closest = glm::clamp(local, -boxHalf, boxHalf);
        glm::vec3 diff = local - closest;
        float dist2 = glm::dot(diff, diff);

        if (dist2 >= radius * radius) return false;

        glm::vec3 localNormal;

        if (dist2 > 1e-8f)
        {
            float dist = std::sqrt(dist2);
            localNormal = -diff / dist;
            outPenetration = radius - dist;
        }
        else
        {
            glm::vec3 faceDist = boxHalf - glm::abs(local);
            int axis = 0;
            if (faceDist.y < faceDist[axis]) axis = 1;
            if (faceDist.z < faceDist[axis]) axis = 2;

            float sign = local[axis] >= 0.0f ? 1.0f : -1.0f;
            localNormal = glm::vec3(0.0f);
            localNormal[axis] = -sign;
            outPenetration = radius + faceDist[axis];
        }

        outNormal = glm::normalize(RB * localNormal);
        return true;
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
