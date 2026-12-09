#include "Conversions.h"

// rot is in euler, not radians
glm::quat vec3ToQuat(glm::vec3 rot)
{
    glm::vec3 rotRad = glm::radians(rot);
    glm::mat4 rotMat(1.0f);
    rotMat = glm::rotate(rotMat, rotRad.x, glm::vec3(1, 0, 0));
    rotMat = glm::rotate(rotMat, rotRad.y, glm::vec3(0, 1, 0));
    rotMat = glm::rotate(rotMat, rotRad.z, glm::vec3(0, 0, 1));
    glm::quat rotQuat = glm::quat_cast(rotMat);
    return rotQuat;
}
