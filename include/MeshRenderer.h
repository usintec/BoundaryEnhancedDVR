#pragma once

#include <glad/glad.h>
#include <vector>

class MeshRenderer
{
public:

    MeshRenderer();
    ~MeshRenderer();

    void createCube();
    void draw() const;

private:

    GLuint VAO;
    GLuint VBO;
    GLuint EBO;
};