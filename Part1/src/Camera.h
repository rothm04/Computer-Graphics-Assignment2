#pragma once

#include <vector>

#include <glm/glm.hpp>

struct Ray
{
    glm::vec3 Position;
    glm::vec3 Direction;
};

class Camera
{
public:
    Camera(glm::vec3 position, glm::vec3 up, glm::vec3 forward, float distance, uint32_t width, uint32_t height, uint32_t samplesX, uint32_t samplesY);
    ~Camera() = default;

    std::vector<Ray> GenerateSamples() const;

private:
    glm::vec3 m_Position, m_Up, m_Forward;
    float m_Distance;
    uint32_t m_Width, m_Height;
    uint32_t m_SamplesX, m_SamplesY;
};