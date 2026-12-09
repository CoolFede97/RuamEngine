#pragma once

#include "Component.h"

namespace RuamEngine
{
    enum class ColliderType
    {
        sphere = 1,
        aabb = 0
    };

    class Collider : public Component
    {
        using Component::Component;

    public:
        Collider();
        virtual ~Collider();
        bool m_trigger = false;
        ColliderType m_type;
        std::string m_colliderName;

        ColliderType type() { return m_type; }
        const std::string& colliderNamer() { return m_colliderName; }
        std::vector<FieldInfo> fields() override
        {
            return
            {
                makeFieldInfo<bool>("m_trigger", m_trigger),
                makeFieldInfo<std::string>("m_colliderName", m_colliderName)
            };
        }
    private:
        std::vector<std::pair<Collider*, Collider*>> m_colliderPairKeys = {}; // Used when this collider is destroyed, so this collider is removed from s_previousCollisions from PhysicsManager
        virtual void GetAndSetWithModelRenderer();

        friend class PhysicsManager;
    };
}
