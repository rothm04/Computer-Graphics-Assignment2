#include <iostream>
#include <algorithm>
#include <execution>

#include <stb/stb_image_write.h>
#include <stb/stb_image.h>
#include <fftw3/fftw3.h>

#include "Camera.h"
#include "Renderer.h"

#define SAMPLES_X 1000
#define SAMPLES_Y 1000

void GenerateImage(const Renderer& renderer, const std::string& inputScene, const std::string& outputName, int32_t samplesX, int32_t samplesY) {
    std::string scenePath = "./res/" + inputScene + ".txt";
    std::string outputPath = outputName + ".png";
    uint8_t* buffer = renderer.RenderScene(scenePath, samplesX, samplesY);
    int result = stbi_write_png(outputPath.c_str(), samplesX, samplesY, 3, buffer, samplesX * 3);
    if(!result) {
        perror("error");
    }
}

struct Frequncies
{
    double fx;
    double fy;
};

Frequncies GenerateFT(const std::string& filename) {
    int32_t w, h, comps;
    std::string inputFilename = filename + ".png";
    uint8_t* buffer = stbi_load(inputFilename.c_str(), &w, &h, &comps, 3);
    double* in = new double[w * h];
    int32_t outputWidth = (w / 2 + 1);
    fftw_complex* out = new fftw_complex[outputWidth * h];

    fftw_plan p;
    
    for(int i = 0; i < w * h; i++) {
        in[i] = buffer[3 * i];
    }
    
    p = fftw_plan_dft_r2c_2d(h, w, in, out, FFTW_ESTIMATE);
    fftw_execute(p);

    uint8_t* outputImg = new uint8_t[w * h];
    double* magnitude = new double[w * h];
    double maxMag = 0.0;
    double maxNonMiddle = 0.0;
    for(int y = 0; y < h; y++) {
        for(int x = 0; x < w; x++) {
            double mag = 0.0;
            if(x < outputWidth) {
                int i = y * outputWidth + x;
                mag = glm::sqrt(out[i][0] * out[i][0] + out[i][1] * out[i][1]);
            }else{
                int i = ((h - y) % h) * outputWidth + (w - x);
                mag = glm::sqrt(out[i][0] * out[i][0] + out[i][1] * out[i][1]);
            }
            magnitude[y * w + x] = mag;
            if(mag > maxMag) {
                maxMag = mag;
            }
            if(mag > maxNonMiddle && (x != 0 && y != 0)) {
                maxNonMiddle = mag;
            }
        }
    }

    double maxFreqX = 0.0;
    double maxFreqY = 0.0;
    double threshold = maxNonMiddle * 0.01;
    for(int y = 0; y < h; y++) {
        for(int x = 0; x < outputWidth; x++) {
            int i = y * outputWidth + x;
            double mag = glm::sqrt(out[i][0] * out[i][0] + out[i][1] * out[i][1]);
            if(mag < threshold) continue;
            if(x == 0 && y == 0) continue;

            double fx = (double) x / w;                
            double fy = (double) (y <= h / 2 ? y : y - h) / h;
            double freq = glm::sqrt(fx * fx + fy * fy);
            maxFreqX = glm::max(maxFreqX, glm::abs(fx));
            maxFreqY = glm::max(maxFreqY, glm::abs(fy));
        }
    }
    printf("max frequency x: %lf\n", maxFreqX);
    printf("max frequency y: %lf\n", maxFreqY);

    for(int y = 0; y < h; y++) {
        for(int x = 0; x < w; x++) {
            int srcY = (y + (h + 1) / 2) % h;
            int srcX = (x + (w + 1) / 2) % w;

            double value = glm::log(1 + magnitude[srcY * w + srcX]);
            double maxMagLog = glm::log(1 + maxMag);

            outputImg[y * w + x] = maxMag > 0 ? static_cast<uint8_t>(255.0 * value / maxMagLog) : 0;
        }
    }
    printf("%lf\n", maxMag);
    std::string outputFilename = filename + "-fft.png";
    stbi_write_png(outputFilename.c_str(), w, h, 1, outputImg, w);

    return { maxFreqX, maxFreqY };
}

int main()
{
    Renderer renderer;
    const char* filenames[] = {
        "scene1",
        "scene2",
        "scene3",
        "scene4",
        "scene5",
        "scene6",
        "scene21",
        "scene41",
        "scene51",
    };
    for(int32_t i = 0; i < sizeof(filenames) / sizeof(const char*); i++)
    {
        GenerateImage(renderer, filenames[i], filenames[i], SAMPLES_X, SAMPLES_Y);
    }

    GenerateImage(renderer, "checkerboard", "checkerboard", SAMPLES_X, SAMPLES_Y);
    Frequncies freq = GenerateFT("checkerboard");
    GenerateImage(renderer, "checkerboard", "checkerboard-resampled", freq.fx * 2 * SAMPLES_X, freq.fy * 2 * SAMPLES_Y);
    
    return 0;
}
