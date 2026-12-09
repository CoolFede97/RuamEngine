#include "SphereCollider.h"
#include "Entity.h"
#include "GizmosManager.h"
#include "PhysicsManager.h"
#include "ModelRenderer.h"
#include "RuamCore/Maths/Utilities/Conversions.h"
#include "glm/geometric.hpp"
#include <glm/gtc/quaternion.hpp>
#include "Transform.h"

#include <algorithm>
#include <algorithm>
#include <cstdlib>

namespace RuamEngine
{
    SphereCollider::SphereCollider(unsigned int entityId) : Collider(entityId), m_center(0,0,0), m_radius(0.5f)
    {
        m_type = ColliderType::sphere;
        PhysicsManager::AddCollider(this);

        for (int ring = 0; ring < 3; ring++)
        {
            for (int i = 0; i < m_gizmoSegments; i++)
            {
                int base = ring * m_gizmoSegments;
                m_indices.push_back(base + i);
                m_indices.push_back(base + (i + 1) % m_gizmoSegments);
            }
        }
    }

    void SphereCollider::renderStart()
    {
        GetAndSetWithModelRenderer();
    }

    void SphereCollider::renderUpdate()
    {
        m_vertices.clear();
        glm::vec3 scale = transform()->globalScale();

        glm::quat rot = vec3ToQuat(transform()->globalRotation());

        glm::vec3 center = transform()->globalPosition() + rot * (m_center * scale) ;
        float radius = m_radius * std::max(std::max(scale.x, scale.y), scale.z);

        for (int i = 0; i < m_gizmoSegments; i++)
        {
            float angle = glm::two_pi<float>() * i/m_gizmoSegments;
            m_vertices.push_back({center + glm::vec3(cos(angle), sin(angle), 0) * radius});
        }
        for (int i = 0; i < m_gizmoSegments; i++)
        {
            float angle = glm::two_pi<float>() * i/m_gizmoSegments;
            m_vertices.push_back({center + glm::vec3(cos(angle), 0, sin(angle)) * radius});
        }
        for (int i = 0; i < m_gizmoSegments; i++)
        {
            float angle = glm::two_pi<float>() * i/m_gizmoSegments;
            m_vertices.push_back({center + glm::vec3(0, cos(angle), sin(angle)) * radius});
        }
        GizmosManager::PushColliderGizmo(m_vertices, m_indices);
    }

    void SphereCollider::GetAndSetWithModelRenderer()
    {
        ModelRenderer* mr = getComponent<ModelRenderer>();
        if (mr && mr->m_model)
        {
            const AABB& aabb = mr->m_model->aabb();
            m_radius = fmax(glm::length(aabb.min), glm::length(aabb.max));
        }
    }
    DEF_REGISTER_COMPONENT(SphereCollider);
}
