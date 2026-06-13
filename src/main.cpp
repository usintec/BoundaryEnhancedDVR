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
#include <vector>

int main()
{
    //-----------------------------------
    // GLFW
    //-----------------------------------

    glfwInit();

    GLFWwindow *window =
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
    // Load FLAIR
    //-----------------------------------

    auto flair =
        NiftiLoader::load(
            "assets/BraTS20_Training_070_flair.nii");

    std::cout
        << "FLAIR Loaded: "
        << flair.width << " x "
        << flair.height << " x "
        << flair.depth
        << std::endl;

    //-----------------------------------
    // Upload FLAIR EMRI
    //-----------------------------------

    VolumeTexture flairTex;

    flairTex.uploadFloat(
        flair.width,
        flair.height,
        flair.depth,
        flair.voxels.data());

    //-----------------------------------
    // Upload T1ce MRI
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
            "assets/BraTS20_Training_070_seg.nii",
            false);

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
    // Shader + backface FBO
    //-----------------------------------

    Shader shader(
        "shaders/Volume.vert",
        "shaders/Volume.frag");

    // Back-face shader writes texture coordinates to a render target
    Shader backfaceShader(
        "shaders/Volume.vert",
        "shaders/Backface.frag");

    // Create framebuffer and texture for back-face positions
    GLuint backFBO = 0;
    GLuint backTex = 0;
    GLuint backDepthRBO = 0;

    int winW = 800;
    int winH = 600;

    glGenFramebuffers(1, &backFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, backFBO);

    glGenTextures(1, &backTex);
    glBindTexture(GL_TEXTURE_2D, backTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, winW, winH, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, backTex, 0);

    // Depth renderbuffer for correct depth testing when rendering backfaces
    glGenRenderbuffers(1, &backDepthRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, backDepthRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, winW, winH);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, backDepthRBO);

    GLenum fboStatus = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (fboStatus != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "Backface FBO incomplete: " << fboStatus << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    //-----------------------------------
    // Render Loop
    //-----------------------------------

    while (!glfwWindowShouldClose(window))
    {
        //-----------------------------------
        // Clear
        //-----------------------------------

        glClearColor(0.01f, 0.01f, 0.015f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        //-----------------------------------
        // Matrices
        //-----------------------------------

        glm::mat4 model = glm::mat4(1.0f);

        float angle = glfwGetTime() * 0.25f;
        model = glm::rotate(model, angle, glm::vec3(0.0f, 1.0f, 0.0f));

        glm::mat4 view = glm::lookAt(glm::vec3(0.0f, 0.0f, 4.0f), glm::vec3(0.0f), glm::vec3(0.0f, 1.0f, 0.0f));

        glm::mat4 projection = glm::perspective(glm::radians(45.0f), float(winW) / float(winH), 0.1f, 100.0f);
        
        //-----------------------------------
        // First pass: render back-face texture (store cube coordinates)
        //-----------------------------------

        glBindFramebuffer(GL_FRAMEBUFFER, backFBO);
        glViewport(0, 0, winW, winH);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glEnable(GL_CULL_FACE);
        glCullFace(GL_FRONT);
        backfaceShader.use();
        backfaceShader.setMat4("model", model);
        backfaceShader.setMat4("view", view);
        backfaceShader.setMat4("projection", projection);
        cube.draw();
        
        // Second pass: main volume render
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, winW, winH);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glCullFace(GL_BACK);
        shader.use();

        shader.setMat4("model", model);
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);

        shader.setVec3("cameraPos", 0.0f, 0.0f, 4.0f);
        shader.setVec3("lightPos", 2.0f, 2.0f, 2.0f);

        // Bind volume and label textures
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_3D, brainTex.id);
        shader.setInt("volumeTex", 0);

        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_3D, segTex.id);
        shader.setInt("labelTex", 1);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_3D,flairTex.id);
        shader.setInt("flairTex",2);

        // Back-face texture (screen aligned)
        glActiveTexture(GL_TEXTURE3);
        glBindTexture(GL_TEXTURE_2D,backTex);
        shader.setInt("backfaceTex",3);
        shader.setVec2("screenSize", (float)winW, (float)winH);

        // Draw proxy cube for volume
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