#include "MeshExtraction.h"

std::vector<unsigned char>
MeshExtraction::extractTumorMask(
    const std::vector<float>& labels)
{
    std::vector<unsigned char>
        mask(labels.size());

    for (size_t i = 0;i < labels.size();i++)
    {
        mask[i] =
            labels[i] > 0.5f
            ? 255
            : 0;
    }

    return mask;
}

std::vector<float>
MeshExtraction::computeBoundary(
    const std::vector<unsigned char>& mask,
    int width,
    int height)
{
    std::vector<float>
        boundary(
            width * height,
            0.0f);

    for (int y = 1;y < height - 1;y++)
    {
        for (int x = 1;x < width - 1;x++)
        {
            int idx =
                y * width + x;

            float gx =
                mask[idx + 1]
                -
                mask[idx - 1];

            float gy =
                mask[idx + width]
                -
                mask[idx - width];

            boundary[idx] =
                sqrt(
                    gx * gx
                    +
                    gy * gy);
        }
    }

    return boundary;
}