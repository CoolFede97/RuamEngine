#pragma once

#include "Component.h"
#include "SSBO.h"
#include "Vec3.h"
#include "Vertex.h"
#include "RenderingConstants.h"
#include "Collider.h"
namespace RuamEngine
{
    class BoxCollider : public Collider
    {
        using Collider::Collider;

    public:
        BoxCollider(unsigned int entityId);

        glm::vec3 m_center = {0, 0, 0};
        glm::vec3 m_halfSize = {0.5, 0.5, 0.5};

        std::vector<FieldInfo> fields() override
        {
            auto f = Collider::fields();
            f.push_back(makeFieldInfo<glm::vec3>("m_center", m_center));
            f.push_back(makeFieldInfo<glm::vec3>("m_halfSize", m_halfSize));
            return f;
        }

       	void renderUpdate() override;
        void renderStart() override;

    private:
        void GetAndSetWithModelRenderer(); // Adjusts size by looking at ModelRenderer

        std::vector<GizmoVertex> m_vertices = {};
        std::vector<unsigned int> m_indices =
        {
            0, 1, 1, 2, 2, 3, 3, 0, // Bottom face
            4, 5, 5, 6, 6, 7, 7, 4, // Top face
            0, 4, 1, 5, 2, 6, 3, 7 // 4 lateral edges
        };

        DECL_REGISTER_COMPONENT(BoxCollider);
    };
}
