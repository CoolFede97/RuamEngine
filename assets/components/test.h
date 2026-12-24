#pragma once
// RUAMENGINE_GENERATED_COMPONENT: test
#include "Component.h"

namespace RuamEngine
{
    class test : public Component
    {
    public:
        using Component::Component;

        std::vector<FieldInfo> fields() override { return {}; }
        void start() override;
        void update() override;
        void renderUpdate() override;
        void renderStart() override;

        DECL_REGISTER_COMPONENT(test);
    };
}
