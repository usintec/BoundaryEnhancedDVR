#pragma once

#include <vector>
#include <string>

struct Volume
{
    int width;
    int height;
    int depth;

    float minValue;
    float maxValue;

    std::vector<float> voxels;
};

class VolumeLoader
{
public:

    static Volume loadRAW(
        const std::string& filename,
        int width,
        int height,
        int depth);

private:

    static void normalizeVolume(
        Volume& volume);
};