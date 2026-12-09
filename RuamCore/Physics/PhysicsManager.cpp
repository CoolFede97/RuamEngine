#include "PhysicsManager.h"
#include "Collider.h"
#include "Collision.h"
#include "Rigidbody.h"
#include "RuamTime.h"
#include "Transform.h"
#include "Entity.h"

namespace RuamEngine
{
    std::vector<Collider*> PhysicsManager::s_colliders = {};
    std::map<colliderPairKey, Collision> PhysicsManager::s_previousCollisions = {};

    void PhysicsManager::Update()
    {
        std::cout << s_colliders.size() << "\n";
        std::set<unsigned int> rbIdsUpdated = {};
        for (Collider* col : s_colliders)
        {
            Rigidbody* rb = col->getComponent<Rigidbody>();
            if (!col->enabled() || !rb || rbIdsUpdated.count(rb->id())) continue;
            rb->m_velocity *= 1.f / (1.f + rb->m_drag * RuamTime::DeltaTime()); // Apply drag
            if (rb->m_useGravity) rb->m_velocity += rb->m_gravity * RuamTime::DeltaTime(); // Apply gravity
            rb->transform()->translate(rb->m_velocity*RuamTime::DeltaTime()); // Translate according to velocity
            rbIdsUpdated.insert(rb->id());
        }
        std::vector<Collision> collisions = {};

        for (int i = 0; i < s_colliders.size(); i++)
        {
            for (int j = i + 1; j < s_colliders.size(); j++)
            {
                glm::vec3 normal = glm::vec3(0,0,0);
                float penetration = 0;

                Collider* colA = s_colliders[i];
                Collider* colB = s_colliders[j];
                if (!colA || !colB) continue;

                if (CheckOverlap(colA, colB, normal, penetration))
                {
                    collisions.push_back({s_colliders[i], s_colliders[j], normal, penetration});
                }
            }
        }

        for (Collision& col : collisions) ResolveCollision(col);

        std::map<colliderPairKey, Collision> currentCollisions;
        for (Collision& col : collisions)
        {
            colliderPairKey pair = {col.a, col.b};
            currentCollisions[pair] = col;
            col.a->m_colliderPairKeys.push_back(pair);
            col.b->m_colliderPairKeys.push_back(pair);
            CollisionInfo colInfoA {col.b, col.normal, col.penetration};
            CollisionInfo colInfoB {col.a, -col.normal, col.penetration};
            if (!s_previousCollisions.count(pair)) { pair.first->entity()->onCollisionEnter(colInfoA); pair.second->entity()->onCollisionEnter(colInfoB);}
            else { pair.first->entity()->onCollisionStay(colInfoA); pair.second->entity()->onCollisionStay(colInfoB);}
        }
        for (auto& [key, oldCollision] : s_previousCollisions)
        {
            CollisionInfo colInfoA { oldCollision.b, oldCollision.normal, oldCollision.penetration };
            CollisionInfo colInfoB { oldCollision.a, -oldCollision.normal, oldCollision.penetration };
            if (!currentCollisions.count(key)) { key.first->entity()->onCollisionExit(colInfoA); key.second->entity()->onCollisionExit(colInfoB); }
        }
        s_previousCollisions = currentCollisions;
    }

    void PhysicsManager::AddCollider(Collider* col)
    {
        s_colliders.push_back(col);
    }
    void PhysicsManager::RemoveCollider(Collider* col)
    {
        auto it = std::find(s_colliders.begin(), s_colliders.end(), col);
        if (it != s_colliders.end()) s_colliders.erase(it);

        for (colliderPairKey cpk : col->m_colliderPairKeys)
        {
            s_previousCollisions.erase(cpk);
        }
    }
}
