#include "Camera.h"

#include <iostream>

Camera::Camera(glm::vec3 position, glm::vec3 up, glm::vec3 forward, float distance, uint32_t width, uint32_t height, uint32_t samplesX, uint32_t samplesY)
    : m_Position(position), m_Up(up), m_Forward(forward), m_Distance(distance), m_Width(width), m_Height(height), m_SamplesX(samplesX), m_SamplesY(samplesY) {}

std::vector<Ray> Camera::GenerateSamples() const
{
    glm::vec3 forward = glm::normalize(m_Forward);
    glm::vec3 up = glm::normalize(m_Up);
    glm::vec3 right = glm::normalize(glm::cross(forward, up));

    float width = static_cast<float>(m_Width);
    float height = static_cast<float>(m_Height);
    float dx = width / m_SamplesX;//TODO: check
    float dy = height / m_SamplesY;
    
    glm::vec3 center = (m_Distance * forward) + m_Position;
    glm::vec3 pixelOffset = (dx / 2) * right + (dy / 2) * -up; // TODO: Verify this
    glm::vec3 topLeft = center + width/2 * -right + height/2 * up + pixelOffset;

    std::vector<Ray> samples(m_SamplesX * m_SamplesY);
    for(uint32_t y = 0; y < m_SamplesY; y++)
    {
        for(uint32_t x = 0; x < m_SamplesX; x++)
        {
            size_t index = y * m_SamplesX + x;
            glm::vec3 sample = topLeft + x * dx * right + y * dy * -up;
            samples[index] = {
                m_Position,
                glm::normalize(sample - m_Position)
            };
        }
    }
    return samples;
}