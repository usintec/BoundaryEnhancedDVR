#pragma once

#include <string>
#include <vector>

class NiftiVolume
{
public:
    int width;
    int height;
    int depth;

    std::vector<float> voxels;
};

class NiftiLoader
{
public:
    static NiftiVolume load(
        const std::string &path,
        bool normalize = true);
};