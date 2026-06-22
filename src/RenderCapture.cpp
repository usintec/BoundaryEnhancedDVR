#include "RenderCapture.h"

#include <glad/glad.h>

std::vector<float>
RenderCapture::captureGray(
    int width,
    int height)
{
    std::vector<unsigned char> rgb(
        width * height * 3);

    glReadPixels(
        0,
        0,
        width,
        height,
        GL_RGB,
        GL_UNSIGNED_BYTE,
        rgb.data());

    std::vector<float> gray(
        width * height);

    for (size_t i = 0;i < gray.size();i++)
    {
        float r =
            rgb[i * 3 + 0] / 255.0f;

        float g =
            rgb[i * 3 + 1] / 255.0f;

        float b =
            rgb[i * 3 + 2] / 255.0f;

        gray[i] =
            0.299f * r +
            0.587f * g +
            0.114f * b;
    }

    return gray;
}
std::vector<unsigned char>
RenderCapture::captureMask(
    int width,
    int height,
    float threshold)
{
    auto image =
        captureGray(
            width,
            height);

    std::vector<unsigned char>
        mask(image.size());

    for (size_t i = 0;i < image.size();i++)
    {
        mask[i] =
            image[i] > threshold;
    }

    return mask;
}

std::vector<float>
RenderCapture::captureFloatImage(
    int width,
    int height)
{
    return captureGray(
        width,
        height);
}

std::vector<unsigned char>
RenderCapture::extractMask(
    const std::vector<float>& image,
    int width,
    int height,
    float threshold)
{
    std::vector<unsigned char>
        mask(image.size());

    for (size_t i = 0;i < image.size();i++)
    {
        mask[i] =
            image[i] > threshold;
    }

    return mask;
}

std::vector<float>
RenderCapture::extractBoundary(
    const std::vector<float>& image,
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
                image[idx + 1]
                -
                image[idx - 1];

            float gy =
                image[idx + width]
                -
                image[idx - width];

            boundary[idx] =
                sqrt(
                    gx * gx +
                    gy * gy);
        }
    }

    return boundary;
}
std::vector<float>
RenderCapture::extractTumorPixels(
    const std::vector<float>& image,
    const std::vector<unsigned char>& mask)
{
    std::vector<float> pixels;

    for (size_t i = 0;i < image.size();i++)
    {
        if (mask[i])
        {
            pixels.push_back(
                image[i]);
        }
    }

    return pixels;
}
std::vector<float>
RenderCapture::extractBackgroundPixels(
    const std::vector<float>& image,
    const std::vector<unsigned char>& mask)
{
    std::vector<float> pixels;

    for (size_t i = 0;i < image.size();i++)
    {
        if (!mask[i])
        {
            pixels.push_back(
                image[i]);
        }
    }

    return pixels;
}