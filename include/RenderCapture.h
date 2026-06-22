#pragma once

#include <vector>

class RenderCapture
{
public:

    static std::vector<float>
        captureFloatImage(
            int width,
            int height);

    static std::vector<unsigned char>
        extractMask(
            const std::vector<float>& image,
            int width,
            int height,
            float threshold = 0.2f);

    static std::vector<float>
        extractBoundary(
            const std::vector<float>& image,
            int width,
            int height);

    static std::vector<float>
        extractTumorPixels(
            const std::vector<float>& image,
            const std::vector<unsigned char>& mask);

    static std::vector<float>
        extractBackgroundPixels(
            const std::vector<float>& image,
            const std::vector<unsigned char>& mask);

    static std::vector<float> captureGray(
        int width,
        int height);

    static std::vector<unsigned char> captureMask(
        int width,
        int height,
        float threshold = 0.2f);
};