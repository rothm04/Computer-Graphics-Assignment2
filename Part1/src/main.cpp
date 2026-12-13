#include <iostream>
#include <algorithm>
#include <execution>

#include <stb/stb_image_write.h>

#include "Camera.h"
#include "Renderer.h"

#define SAMPLES_X 1000
#define SAMPLES_Y 1000

int main()
{
    printf("Hello world\n");
    // Camera camera(glm::vec3(0.0f, 0.0f, 1.0f), 1, 2, 2, SAMPLES_X, SAMPLES_Y);
    
    // TODO: Remove debug, just draws the direction of the ray to see if the resulting image looks like a gradient of green, yellow and red
    // uint8_t* buffer = new uint8_t[SAMPLES_X * SAMPLES_Y * 3];
    // std::vector<glm::vec3> samples = camera.GenerateSamples();
    // for(uint32_t i = 0; i < samples.size(); i++)
    // {
    //     glm::vec3 sampleColor = (samples[i] + glm::vec3(1.0f, 1.0f, 1.0f)) / 2.0f;
    //     buffer[3 * i + 0] = static_cast<uint8_t>(sampleColor.r * 255);
    //     buffer[3 * i + 1] = static_cast<uint8_t>(sampleColor.g * 255);
    //     buffer[3 * i + 2] = static_cast<uint8_t>(sampleColor.b * 255);
    // }
    Renderer renderer;
    uint8_t* buffer = renderer.RenderScene("./res/scene2.txt");
    int result = stbi_write_png("./output.png", SAMPLES_X, SAMPLES_Y, 3, buffer, SAMPLES_X * 3);
    if(!result) {
        perror("error");
    }

    return 0;
}