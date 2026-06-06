#pragma once

#include <glad/glad.h>

class VolumeTexture
{
public:

    GLuint id;

    VolumeTexture();

    void uploadFloat(
        int width,
        int height,
        int depth,
        const float* data);
};