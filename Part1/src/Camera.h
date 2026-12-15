#pragma once

#include <vector>

#include <glm/glm.hpp>

struct Ray
{
    glm::dvec3 Position;
    glm::dvec3 Direction;
};

class Camera
{
public:
    Camera(glm::dvec3 position, glm::dvec3 up, glm::dvec3 forward, double distance, uint32_t width, uint32_t height, uint32_t samplesX, uint32_t samplesY);
    ~Camera() = default;

    std::vector<Ray> GenerateSamples() const;

private:
    glm::dvec3 m_Position, m_Up, m_Forward;
    double m_Distance;
    uint32_t m_Width, m_Height;
    uint32_t m_SamplesX, m_SamplesY;
};