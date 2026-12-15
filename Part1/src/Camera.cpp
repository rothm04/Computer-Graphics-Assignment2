#include "Camera.h"

#include <iostream>

Camera::Camera(glm::dvec3 position, glm::dvec3 up, glm::dvec3 forward, double distance, uint32_t width, uint32_t height, uint32_t samplesX, uint32_t samplesY)
    : m_Position(position), m_Up(up), m_Forward(forward), m_Distance(distance), m_Width(width), m_Height(height), m_SamplesX(samplesX), m_SamplesY(samplesY) {}

std::vector<Ray> Camera::GenerateSamples() const
{
    glm::dvec3 forward = glm::normalize(m_Forward);
    glm::dvec3 up = glm::normalize(m_Up);
    glm::dvec3 right = glm::normalize(glm::cross(forward, up));

    double width = static_cast<double>(m_Width);
    double height = static_cast<double>(m_Height);
    double dx = width / m_SamplesX;
    double dy = height / m_SamplesY;
    
    glm::dvec3 center = (m_Distance * forward) + m_Position;
    glm::dvec3 pixelOffset = (dx / 2) * right + (dy / 2) * -up;
    glm::dvec3 topLeft = center + width/2 * -right + height/2 * up + pixelOffset;

    std::vector<Ray> samples(m_SamplesX * m_SamplesY);
    for(uint32_t y = 0; y < m_SamplesY; y++)
    {
        for(uint32_t x = 0; x < m_SamplesX; x++)
        {
            size_t index = y * m_SamplesX + x;
            glm::dvec3 sample = topLeft + x * dx * right + y * dy * -up;
            samples[index] = {
                m_Position,
                glm::normalize(sample - m_Position)
            };
        }
    }
    return samples;
}