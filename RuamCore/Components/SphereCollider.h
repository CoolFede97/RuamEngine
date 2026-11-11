#pragma once

#include "Collider.h"
#include "Component.h"
#include "Vertex.h"
namespace RuamEngine
{
    class SphereCollider : public Collider
    {
        using Collider::Collider;

    public:
        SphereCollider(unsigned int entityId);

        glm::vec3 m_center = {0, 0, 0};
        float m_radius = 1;
        int m_gizmoSegments = 30;
        std::vector<FieldInfo> fields() override
        {
            auto f = Collider::fields();
            f.push_back(makeFieldInfo<glm::vec3>("m_center", m_center));
            f.push_back(makeFieldInfo<float>("m_radius", m_radius));
            f.push_back(makeFieldInfo<int>("m_gizmoSegments", m_gizmoSegments));
            return f;
        }

       	void renderUpdate() override;
        void renderStart() override;
    private:
        std::vector<unsigned int> m_indices = {};
        std::vector<GizmoVertex> m_vertices = {};
        void GetAndSetWithModelRenderer() override;
        DECL_REGISTER_COMPONENT(SphereCollider);
    };
}
