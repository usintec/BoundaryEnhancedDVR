#include "RenderCapture.h"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <algorithm>
#include <cmath>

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

    for (size_t i = 0; i < gray.size(); i++)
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

    for (size_t i = 0; i < image.size(); i++)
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
    const std::vector<float> &image,
    int width,
    int height,
    float threshold)
{
    std::vector<unsigned char>
        mask(image.size());

    for (size_t i = 0; i < image.size(); i++)
    {
        mask[i] =
            image[i] > threshold;
    }

    return mask;
}

std::vector<float>
RenderCapture::extractBoundary(
    const std::vector<float> &image,
    int width,
    int height)
{
    std::vector<float>
        boundary(
            width * height,
            0.0f);

    for (int y = 1; y < height - 1; y++)
    {
        for (int x = 1; x < width - 1; x++)
        {
            int idx =
                y * width + x;

            float gx =
                image[idx + 1] -
                image[idx - 1];

            float gy =
                image[idx + width] -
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
    const std::vector<float> &image,
    const std::vector<unsigned char> &mask)
{
    std::vector<float> pixels;

    for (size_t i = 0; i < image.size(); i++)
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
    const std::vector<float> &image,
    const std::vector<unsigned char> &mask)
{
    std::vector<float> pixels;

    for (size_t i = 0; i < image.size(); i++)
    {
        if (!mask[i])
        {
            pixels.push_back(
                image[i]);
        }
    }

    return pixels;
}

static bool intersectUnitCube(const glm::vec3 &ro, const glm::vec3 &rd, float &tmin, float &tmax)
{
    // unit cube from -1 to 1
    tmin = -1e20f;
    tmax = 1e20f;

    for (int i = 0; i < 3; ++i)
    {
        float origin = ((&ro.x)[i]);
        float dir = ((&rd.x)[i]);
        float t1 = (-1.0f - origin) / (dir + 1e-12f);
        float t2 = (1.0f - origin) / (dir + 1e-12f);
        if (t1 > t2)
            std::swap(t1, t2);
        if (t1 > tmin)
            tmin = t1;
        if (t2 < tmax)
            tmax = t2;
        if (tmin > tmax)
            return false;
    }

    return true;
}

static inline float sampleVolumeNearest(const std::vector<float> &vox, int w, int h, int d, const glm::vec3 &tex)
{
    int xi = int(std::round(tex.x * (w - 1)));
    int yi = int(std::round(tex.y * (h - 1)));
    int zi = int(std::round(tex.z * (d - 1)));

    int x = std::max(0, std::min(w - 1, xi));
    int y = std::max(0, std::min(h - 1, yi));
    int z = std::max(0, std::min(d - 1, zi));

    return vox[z * w * h + y * w + x];
}

std::vector<unsigned char>
RenderCapture::projectSegmentationMask(
    const std::vector<float> &segVoxels,
    int volW, int volH, int volD,
    const glm::mat4 &model,
    const glm::mat4 &view,
    const glm::mat4 &projection,
    int winW, int winH,
    float threshold)
{
    std::vector<unsigned char> mask(winW * winH, 0);

    glm::mat4 mvp = projection * view * model;
    glm::mat4 inv = glm::inverse(mvp);

    for (int y = 0; y < winH; ++y)
    {
        for (int x = 0; x < winW; ++x)
        {
            float nx = (2.0f * (x + 0.5f) / float(winW) - 1.0f);
            float ny = (2.0f * (y + 0.5f) / float(winH) - 1.0f);

            glm::vec4 nearClip(nx, ny, -1.0f, 1.0f);
            glm::vec4 farClip(nx, ny, 1.0f, 1.0f);

            glm::vec4 pNear = inv * nearClip;
            pNear /= pNear.w;
            glm::vec4 pFar = inv * farClip;
            pFar /= pFar.w;

            glm::vec3 ro = glm::vec3(pNear);
            glm::vec3 rd = glm::normalize(glm::vec3(pFar - pNear));

            float t0, t1;
            if (!intersectUnitCube(ro, rd, t0, t1))
                continue;

            // step in texture space - choose step so we sample roughly along voxel size
            int maxDim = std::max(std::max(volW, volH), volD);
            float len = t1 - t0;
            int steps = std::max(8, int(maxDim * std::fabs(len) * 0.5f));
            float dt = len / float(steps);

            bool hit = false;
            for (int s = 0; s <= steps; ++s)
            {
                float t = t0 + s * dt;
                glm::vec3 p = ro + rd * t;                    // in model cube coords [-1,1]
                glm::vec3 tex = (p + glm::vec3(1.0f)) * 0.5f; // [0,1]
                if (tex.x < 0.0f || tex.x > 1.0f || tex.y < 0.0f || tex.y > 1.0f || tex.z < 0.0f || tex.z > 1.0f)
                    continue;

                float v = sampleVolumeNearest(segVoxels, volW, volH, volD, tex);
                if (v > threshold)
                {
                    hit = true;
                    break;
                }
            }

            if (hit)
                mask[y * winW + x] = 255;
        }
    }

    return mask;
}

std::vector<float>
RenderCapture::projectVolumeImage(
    const std::vector<float> &voxels,
    int volW, int volH, int volD,
    const glm::mat4 &model,
    const glm::mat4 &view,
    const glm::mat4 &projection,
    int winW, int winH)
{
    std::vector<float> image(winW * winH, 0.0f);

    glm::mat4 mvp = projection * view * model;
    glm::mat4 inv = glm::inverse(mvp);

    for (int y = 0; y < winH; ++y)
    {
        for (int x = 0; x < winW; ++x)
        {
            float nx = (2.0f * (x + 0.5f) / float(winW) - 1.0f);
            float ny = (2.0f * (y + 0.5f) / float(winH) - 1.0f);

            glm::vec4 nearClip(nx, ny, -1.0f, 1.0f);
            glm::vec4 farClip(nx, ny, 1.0f, 1.0f);

            glm::vec4 pNear = inv * nearClip;
            pNear /= pNear.w;
            glm::vec4 pFar = inv * farClip;
            pFar /= pFar.w;

            glm::vec3 ro = glm::vec3(pNear);
            glm::vec3 rd = glm::normalize(glm::vec3(pFar - pNear));

            float t0, t1;
            if (!intersectUnitCube(ro, rd, t0, t1))
                continue;

            int maxDim = std::max(std::max(volW, volH), volD);
            float len = t1 - t0;
            int steps = std::max(8, int(maxDim * std::fabs(len) * 0.5f));
            float dt = len / float(steps);

            float maxVal = 0.0f;
            for (int s = 0; s <= steps; ++s)
            {
                float t = t0 + s * dt;
                glm::vec3 p = ro + rd * t;                    // in model cube coords [-1,1]
                glm::vec3 tex = (p + glm::vec3(1.0f)) * 0.5f; // [0,1]
                if (tex.x < 0.0f || tex.x > 1.0f || tex.y < 0.0f || tex.y > 1.0f || tex.z < 0.0f || tex.z > 1.0f)
                    continue;

                float v = sampleVolumeNearest(voxels, volW, volH, volD, tex);
                if (v > maxVal)
                    maxVal = v;
            }

            image[y * winW + x] = maxVal;
        }
    }

    return image;
}