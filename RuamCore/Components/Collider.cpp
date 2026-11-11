#include "Collider.h"
#include "PhysicsManager.h"

namespace RuamEngine
{
    Collider::~Collider()
    {
        std::cout << "Collider destroyed!\n";
        PhysicsManager::RemoveCollider(this);
    }
    void Collider::GetAndSetWithModelRenderer()
    {

    }
}
