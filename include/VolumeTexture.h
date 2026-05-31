#pragma once

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "VolumeLoader.h"

class VolumeTexture
{
public:

    VolumeTexture();

    ~VolumeTexture();

    bool create(
        const Volume& volume);

    void bind(
        GLuint unit = 0) const;

    GLuint getID() const;

    int getWidth() const;
    int getHeight() const;
    int getDepth() const;

private:

    GLuint textureID;

    int width;
    int height;
    int depth;
};