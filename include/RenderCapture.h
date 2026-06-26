#pragma once

#include <vector>
#include <glm/glm.hpp>

class RenderCapture
{
public:
    static std::vector<float>
    captureFloatImage(
        int width,
        int height);

    static std::vector<unsigned char>
    extractMask(
        const std::vector<float> &image,
        int width,
        int height,
        float threshold = 0.2f);

    static std::vector<float>
    extractBoundary(
        const std::vector<float> &image,
        int width,
        int height);

    static std::vector<float>
    extractTumorPixels(
        const std::vector<float> &image,
        const std::vector<unsigned char> &mask);

    static std::vector<float>
    extractBackgroundPixels(
        const std::vector<float> &image,
        const std::vector<unsigned char> &mask);

    static std::vector<float> captureGray(
        int width,
        int height);

    static std::vector<unsigned char> captureMask(
        int width,
        int height,
        float threshold = 0.2f);

    // Project a segmentation volume into a 2D mask from the given camera
    static std::vector<unsigned char> projectSegmentationMask(
        const std::vector<float> &segVoxels,
        int volW, int volH, int volD,
        const glm::mat4 &model,
        const glm::mat4 &view,
        const glm::mat4 &projection,
        int winW, int winH,
        float threshold = 0.5f);

    // Project a volume (intensity) into a 2D image using max-intensity projection
    static std::vector<float> projectVolumeImage(
        const std::vector<float> &voxels,
        int volW, int volH, int volD,
        const glm::mat4 &model,
        const glm::mat4 &view,
        const glm::mat4 &projection,
        int winW, int winH);
};