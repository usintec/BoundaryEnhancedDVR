#include "VolumeTexture.h"

#include <iostream>

VolumeTexture::VolumeTexture()
{
    textureID = 0;

    width = 0;
    height = 0;
    depth = 0;
}

VolumeTexture::~VolumeTexture()
{
    if (textureID != 0)
    {
        glDeleteTextures(
            1,
            &textureID);
    }
}

GLuint VolumeTexture::getID() const
{
    return textureID;
}

int VolumeTexture::getWidth() const
{
    return width;
}

int VolumeTexture::getHeight() const
{
    return height;
}

int VolumeTexture::getDepth() const
{
    return depth;
}

void VolumeTexture::bind(
    GLuint unit) const
{
    glActiveTexture(
        GL_TEXTURE0 + unit);

    glBindTexture(
        GL_TEXTURE_3D,
        textureID);
}
//Create Texture
bool VolumeTexture::create(
    const Volume& volume)
{
    width = volume.width;
    height = volume.height;
    depth = volume.depth;

    glGenTextures(
        1,
        &textureID);

    glBindTexture(
        GL_TEXTURE_3D,
        textureID);
    /*
        Upload MRI Data
        This creates:
        128 × 128 × 128
        floating-point volume on GPU.
    */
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
        volume.voxels.data());
    /*
        Filtering
        For medical visualization:
        Linear filtering is important.
        Nearest filtering creates voxel artifacts.
    */
    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR);

    glTexParameteri(
        GL_TEXTURE_3D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR);

    //Prevents sampling outside volume bounds.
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
    //Cleanup
    glBindTexture(
        GL_TEXTURE_3D,
        0);

    std::cout
        << "3D Texture Created: "
        << width
        << " x "
        << height
        << " x "
        << depth
        << std::endl;

    return true;
}