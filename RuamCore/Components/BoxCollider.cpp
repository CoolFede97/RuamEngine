#include "BoxCollider.h"
#include "Collider.h"
#include "Component.h"
#include "GizmosManager.h"
#include "ModelRenderer.h"
#include "PhysicsManager.h"
#include "Entity.h"
#include "RuamCore/Maths/Utilities/Conversions.h"
#include "SceneManager.h"
#include "Transform.h"
#include "glm/trigonometric.hpp"
#include <glm/gtc/quaternion.hpp>

namespace RuamEngine
{
    BoxCollider::BoxCollider(unsigned int entityId) : Collider(entityId), m_center(0,0,0), m_halfSize(0.5, 0.5, 0.5)
    {
        m_type = ColliderType::aabb;
        PhysicsManager::AddCollider(this);
    }

    void BoxCollider::renderStart()
    {
        GetAndSetWithModelRenderer();
    }
    void BoxCollider::renderUpdate()
    {
        m_vertices.clear();
        glm::vec3 boxScale = transform()->globalScale();

        glm::quat boxRot = vec3ToQuat(transform()->globalRotation());

        glm::vec3 boxCenter = transform()->globalPosition() + boxRot * (m_center * boxScale);
        glm::vec3 halfX = boxRot * glm::vec3(m_halfSize.x * boxScale.x, 0, 0);
        glm::vec3 halfY = boxRot * glm::vec3(0, m_halfSize.y * boxScale.y, 0);
        glm::vec3 halfZ = boxRot * glm::vec3(0, 0, m_halfSize.z * boxScale.z);

        m_vertices.push_back({boxCenter - halfX - halfY - halfZ});
        m_vertices.push_back({boxCenter + halfX - halfY - halfZ});
        m_vertices.push_back({boxCenter + halfX - halfY + halfZ});
        m_vertices.push_back({boxCenter - halfX - halfY + halfZ});
        m_vertices.push_back({boxCenter - halfX + halfY - halfZ});
        m_vertices.push_back({boxCenter + halfX + halfY - halfZ});
        m_vertices.push_back({boxCenter + halfX + halfY + halfZ});
        m_vertices.push_back({boxCenter - halfX + halfY + halfZ});

        GizmosManager::PushColliderGizmo(m_vertices, m_indices);
    }

    void BoxCollider::GetAndSetWithModelRenderer()
    {
        ModelRenderer* mr = getComponent<ModelRenderer>();
        if (mr && mr->m_model)
        {
            const AABB& aabb = mr->m_model->aabb();
            m_halfSize.x = (aabb.max.x - aabb.min.x)/2;
            m_halfSize.y = (aabb.max.y - aabb.min.z)/2;
            m_halfSize.z = (aabb.max.z - aabb.min.y)/2;
        }
    }

    DEF_REGISTER_COMPONENT(BoxCollider);
}
