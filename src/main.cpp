#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>

#include "NiftiLoader.h"
#include "VolumeTexture.h"
#include "MeshRenderer.h"
#include "Shader.h"

int main()
{
    //-----------------------------------
    // GLFW
    //-----------------------------------

    glfwInit();

    GLFWwindow* window =
        glfwCreateWindow(
            800,
            600,
            "Boundary-Enhanced DVR",
            nullptr,
            nullptr);

    glfwMakeContextCurrent(window);

    gladLoadGLLoader(
        (GLADloadproc)glfwGetProcAddress);

    glViewport(
        0,
        0,
        800,
        600);

    //-----------------------------------
    // OpenGL
    //-----------------------------------

    glEnable(GL_DEPTH_TEST);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA);

    //-----------------------------------
    // Load MRI
    //-----------------------------------

    auto brain =
        NiftiLoader::load(
            "assets/BraTS20_Training_070_t1ce.nii");

    std::cout
        << "MRI Loaded: "
        << brain.width << " x "
        << brain.height << " x "
        << brain.depth
        << std::endl;

    //-----------------------------------
    // Upload MRI
    //-----------------------------------

    VolumeTexture brainTex;

    brainTex.uploadFloat(
        brain.width,
        brain.height,
        brain.depth,
        brain.voxels.data());

    //-----------------------------------
    // Load Segmentation
    //-----------------------------------

    auto seg =
        NiftiLoader::load(
            "assets/BraTS20_Training_070_seg.nii");

    std::cout
        << "Segmentation Loaded: "
        << seg.width << " x "
        << seg.height << " x "
        << seg.depth
        << std::endl;

    //-----------------------------------
    // Upload Segmentation
    //-----------------------------------

    VolumeTexture segTex;

    segTex.uploadFloat(
        seg.width,
        seg.height,
        seg.depth,
        seg.voxels.data());

    //-----------------------------------
    // Cube Proxy Geometry
    //-----------------------------------

    MeshRenderer cube;

    cube.createCube();

    //-----------------------------------
    // Shader
    //-----------------------------------

    Shader shader(
        "shaders/Volume.vert",
        "shaders/Volume.frag");

    //-----------------------------------
    // Render Loop
    //-----------------------------------

    while (!glfwWindowShouldClose(window))
    {
        //-----------------------------------
        // Clear
        //-----------------------------------

        glClearColor(
            0.01f,
            0.01f,
            0.015f,
            1.0f);

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT);

        //-----------------------------------
        // Shader
        //-----------------------------------

        shader.use();

        //-----------------------------------
        // MRI Volume
        //-----------------------------------

        glActiveTexture(
            GL_TEXTURE0);

        glBindTexture(
            GL_TEXTURE_3D,
            brainTex.id);

        shader.setInt(
            "volumeTex",
            0);

        //-----------------------------------
        // Segmentation Volume
        //-----------------------------------

        glActiveTexture(
            GL_TEXTURE1);

        glBindTexture(
            GL_TEXTURE_3D,
            segTex.id);

        shader.setInt(
            "labelTex",
            1);

        //-----------------------------------
        // Camera
        //-----------------------------------

        shader.setVec3(
            "cameraPos",
            0.0f,
            0.0f,
            4.0f);

        shader.setVec3(
            "lightPos",
            2.0f,
            2.0f,
            2.0f);

        //-----------------------------------
        // Matrices
        //-----------------------------------

        glm::mat4 model =
            glm::mat4(1.0f);

        float angle =
            glfwGetTime() *
            0.25f;

        model =
            glm::rotate(
                model,
                angle,
                glm::vec3(
                    0.0f,
                    1.0f,
                    0.0f));

        glm::mat4 view =
            glm::lookAt(
                glm::vec3(
                    0.0f,
                    0.0f,
                    4.0f),
                glm::vec3(
                    0.0f,
                    0.0f,
                    0.0f),
                glm::vec3(
                    0.0f,
                    1.0f,
                    0.0f));

        glm::mat4 projection =
            glm::perspective(
                glm::radians(
                    45.0f),
                800.0f / 600.0f,
                0.1f,
                100.0f);

        shader.setMat4(
            "model",
            model);

        shader.setMat4(
            "view",
            view);

        shader.setMat4(
            "projection",
            projection);

        //-----------------------------------
        // Draw Cube
        //-----------------------------------

        cube.draw();

        //-----------------------------------
        // Present
        //-----------------------------------

        glfwSwapBuffers(window);

        glfwPollEvents();
    }

    glfwTerminate();

    return 0;
}