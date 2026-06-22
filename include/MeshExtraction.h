#pragma once
#pragma once

#include <vector>

class MeshExtraction
{
public:

    static std::vector<unsigned char>
        extractTumorMask(
            const std::vector<float>& labels);

    static std::vector<float>
        computeBoundary(
            const std::vector<unsigned char>& mask,
            int width,
            int height);
};