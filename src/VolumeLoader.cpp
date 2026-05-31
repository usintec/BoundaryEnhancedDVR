#include "../include/VolumeLoader.h"

#include <fstream>
#include <iostream>
#include <algorithm>

Volume VolumeLoader::loadRAW(
    const std::string& filename,
    int width,
    int height,
    int depth)
{
    Volume volume;

    volume.width = width;
    volume.height = height;
    volume.depth = depth;

    size_t voxelCount =
        static_cast<size_t>(
            width *
            height *
            depth);

    std::vector<unsigned char> rawData(
        voxelCount);

    std::ifstream file(
        filename,
        std::ios::binary);

    if (!file)
    {
        throw std::runtime_error(
            "Failed to open volume file: "
            + filename);
    }

    file.read(
        reinterpret_cast<char*>(
            rawData.data()),
        voxelCount);

    file.close();

    volume.voxels.resize(
        voxelCount);

    for (size_t i = 0;
        i < voxelCount;
        i++)
    {
        volume.voxels[i] =
            static_cast<float>(
                rawData[i]);
    }

    normalizeVolume(
        volume);

    std::cout
        << "Volume Loaded: "
        << width << " x "
        << height << " x "
        << depth
        << std::endl;

    return volume;
}

void VolumeLoader::normalizeVolume(
    Volume& volume)
{
    auto minmax =
        std::minmax_element(
            volume.voxels.begin(),
            volume.voxels.end());

    volume.minValue =
        *minmax.first;

    volume.maxValue =
        *minmax.second;

    float range =
        volume.maxValue -
        volume.minValue;

    if (range <= 0.0f)
        return;

    for (float& voxel :
        volume.voxels)
    {
        voxel =
            (voxel -
                volume.minValue)
            / range;
    }
}

/*float getVoxel(
    int x,
    int y,
    int z) const
{
    return voxels[
        x +
            y * width +
            z * width * height];
}
Volume volume =
    VolumeLoader::loadRAW(
        "brain.raw",
        128,
        128,
        128);
*/