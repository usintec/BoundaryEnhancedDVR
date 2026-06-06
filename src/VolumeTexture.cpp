#include "VolumeTexture.h"

VolumeTexture::VolumeTexture()
{
    glGenTextures(
        1,
        &id);
}

void VolumeTexture::uploadFloat(
    int width,
    int height,
    int depth,
    const float* data)
{
    glBindTexture(
        GL_TEXTURE_3D,
        id);

    glTexImage3D(
        GL_TEXTURE_3D,
        0,
        GL_R32F,
        width,
        height,
        depth,
        0,
        GL_RED,
        GL_FLOAT,
        data);

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR);

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR);

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_WRAP_S,
        GL_CLAMP_TO_EDGE);

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_WRAP_T,
        GL_CLAMP_TO_EDGE);

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_WRAP_R,
        GL_CLAMP_TO_EDGE);
}