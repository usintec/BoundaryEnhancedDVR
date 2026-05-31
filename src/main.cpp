#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>

#include "VolumeLoader.h"
#include "VolumeTexture.h"
#include "MeshRenderer.h"
#include "Shader.h"

int main()
{
    //-----------------------------------
    // Init GLFW
    //-----------------------------------

    glfwInit();

    GLFWwindow* window =
        glfwCreateWindow(
            800, 600,
            "Boundary-Enhanced DVR",
            nullptr,
            nullptr);

    glfwMakeContextCurrent(window);

    gladLoadGLLoader(
        (GLADloadproc)glfwGetProcAddress);

    glViewport(0, 0, 800, 600);

    glEnable(GL_DEPTH_TEST);

    //-----------------------------------
    // Load Volume
    //-----------------------------------
    Volume volume =
        VolumeLoader::loadRAW(
            "brain.raw",
            128,
            128,
            128);

    //-----------------------------------
    // Upload to GPU
    //-----------------------------------

    VolumeTexture volumeTex;

    volumeTex.create(volume);

    //-----------------------------------
    // Cube Geometry
    //-----------------------------------

    MeshRenderer cube;
    cube.createCube();

    //-----------------------------------
    // Shader (temporary visual debug)
    //-----------------------------------

    Shader shader(
        "shaders/Volume.vert",
        "shaders/Volume.frag");

    //-----------------------------------
    // Render Loop
    //-----------------------------------

    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.01f, 0.01f, 0.015f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();

        //-----------------------------------
        // MVP (temporary static camera)
        //-----------------------------------

        glm::mat4 model = glm::mat4(1.0f);
        glm::mat4 view = glm::mat4(1.0f);
        glm::mat4 proj = glm::mat4(1.0f);

        shader.setMat4("model", model);
        shader.setMat4("view", view);
        shader.setMat4("projection", proj);

        //-----------------------------------
        // Bind volume (for later stages)
        //-----------------------------------

        volumeTex.bind(0);

        //-----------------------------------
        // Draw cube
        //-----------------------------------

        cube.draw();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}

/*
Add OpenGL Capability Check
Before creating textures:
Typical output:
Max 3D Texture Size: 2048

GLint maxSize;

glGetIntegerv(
    GL_MAX_3D_TEXTURE_SIZE,
    &maxSize);

std::cout
    << "Max 3D Texture Size: "
    << maxSize
    << std::endl;
*/