#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include "MeshRenderer.h"

#include <iostream>

MeshRenderer::MeshRenderer()
{
    VAO = 0;
    VBO = 0;
    EBO = 0;
}

MeshRenderer::~MeshRenderer()
{
    if (EBO) glDeleteBuffers(1, &EBO);
    if (VBO) glDeleteBuffers(1, &VBO);
    if (VAO) glDeleteVertexArrays(1, &VAO);
}

void MeshRenderer::createCube()
{
    float vertices[] =
    {
        // pos            // tex
        -1,-1,-1,        0,0,0,
         1,-1,-1,        1,0,0,
         1, 1,-1,        1,1,0,
        -1, 1,-1,        0,1,0,

        -1,-1, 1,        0,0,1,
         1,-1, 1,        1,0,1,
         1, 1, 1,        1,1,1,
        -1, 1, 1,        0,1,1
    };

    unsigned int indices[] =
    {
        4,5,6, 4,6,7,
        0,2,1, 0,3,2,
        0,7,3, 0,4,7,
        1,2,6, 1,6,5,
        3,7,6, 3,6,2,
        0,1,5, 0,5,4
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    std::cout << "Cube Mesh Created" << std::endl;
}

void MeshRenderer::draw() const
{
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}