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

#include <Evaluation.h>
#include <RenderCapture.h>
#include <MeshExtraction.h>

int main()
{
    double fps = 0.0;

    double lastTime =
        glfwGetTime();

    int frameCount = 0;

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

    Evaluation evaluator;

    struct RenderConfiguration
    {
        std::string name;

        bool boundary;
        bool flair;
        bool illumination;
    };
    std::vector<RenderConfiguration> configs =
    {
        {"Standard DVR",false,false,false},

        {"TF-DVR",false,false,false},

        {"BE-DVR",true,false,false},

        {"BE-DVR-GI",true,false,true},

        {"BE-MDVR",true,true,true}
    };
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

    // Create Offscreen Evaluation FBO
    GLuint evalFBO;
    GLuint evalColorTex;
    GLuint evalDepth;

    glGenFramebuffers(
        1,
        &evalFBO);

    glBindFramebuffer(
        GL_FRAMEBUFFER,
        evalFBO);

    glGenTextures(
        1,
        &evalColorTex);

    glBindTexture(
        GL_TEXTURE_2D,
        evalColorTex);

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA8,
        winW,
        winH,
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        nullptr);

    glFramebufferTexture2D(
        GL_FRAMEBUFFER,
        GL_COLOR_ATTACHMENT0,
        GL_TEXTURE_2D,
        evalColorTex,
        0);

    glGenRenderbuffers(
        1,
        &evalDepth);

    glBindRenderbuffer(
        GL_RENDERBUFFER,
        evalDepth);

    glRenderbufferStorage(
        GL_RENDERBUFFER,
        GL_DEPTH24_STENCIL8,
        winW,
        winH);

    glFramebufferRenderbuffer(
        GL_FRAMEBUFFER,
        GL_DEPTH_STENCIL_ATTACHMENT,
        GL_RENDERBUFFER,
        evalDepth);

    glBindFramebuffer(
        GL_FRAMEBUFFER,
        0);

    bool runEvaluation = false;
    bool evaluationFinished = false;

    //-----------------------------------
    // Evaluation
    //-----------------------------------
    auto gtMask =
        MeshExtraction::
        extractTumorMask(
            seg.voxels);

    auto gtBoundary =
        MeshExtraction::
        computeBoundary(
            gtMask,
            brain.width,
            brain.height);

    evaluator.setGroundTruth(
        gtMask,
        gtBoundary);
    //-----------------------------------
    // Render Loop
    //-----------------------------------

    while (!glfwWindowShouldClose(window))
    {
        frameCount++;

        double current =
            glfwGetTime();

        if (current - lastTime >= 1.0)
        {
            fps =
                frameCount /
                (current - lastTime);

            frameCount = 0;

            lastTime =
                current;
        }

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

        if (runEvaluation && !evaluationFinished)
        {
            for (const auto& cfg : configs)
            {
                glActiveTexture(GL_TEXTURE0);
                glBindTexture(GL_TEXTURE_3D, brainTex.id);
                shader.setInt("volumeTex", 0);

                glActiveTexture(GL_TEXTURE1);
                glBindTexture(GL_TEXTURE_3D, segTex.id);
                shader.setInt("labelTex", 1);

                glActiveTexture(GL_TEXTURE2);
                glBindTexture(GL_TEXTURE_3D, flairTex.id);
                shader.setInt("flairTex", 2);

                glActiveTexture(GL_TEXTURE3);
                glBindTexture(GL_TEXTURE_2D, backTex);
                shader.setInt("backfaceTex", 3);

                //----------------------------------
                // render configuration
                //----------------------------------

                glBindFramebuffer(
                    GL_FRAMEBUFFER,
                    evalFBO);

                glViewport(
                    0,
                    0,
                    winW,
                    winH);

                glClear(
                    GL_COLOR_BUFFER_BIT |
                    GL_DEPTH_BUFFER_BIT);

                shader.use();

                shader.setBool(
                    "useBoundary",
                    cfg.boundary);

                shader.setBool(
                    "useFlair",
                    cfg.flair);

                shader.setBool(
                    "useIllumination",
                    cfg.illumination);

                cube.draw();


                glFinish();

                //----------------------------------
                // FPS Measurement
                //----------------------------------
                double start =
                    glfwGetTime();

                cube.draw();

                glFinish();

                double end =
                    glfwGetTime();

                double fps =
                    1.0 /
                    (end - start);


                //----------------------------------
                // capture image
                //----------------------------------
                auto image =
                    RenderCapture::
                    captureFloatImage(
                        winW,
                        winH);
                //----------------------------------
                // Create Render Mask
                //----------------------------------
                auto renderMask =
                    RenderCapture::
                    extractMask(
                        image,
                        winW,
                        winH);
                //----------------------------------
                // Create Render Boundary
                //----------------------------------
                auto renderBoundary =
                    RenderCapture::
                    extractBoundary(
                        image,
                        winW,
                        winH);
                //----------------------------------
                // Extract Background Region
                //----------------------------------
                auto tumorPixels =
                    RenderCapture::
                    extractTumorPixels(
                        image,
                        renderMask);
                //----------------------------------
                // Extract Background Region
                //----------------------------------
                auto backgroundPixels =
                    RenderCapture::
                    extractBackgroundPixels(
                        image,
                        renderMask);
                //----------------------------------
                // evaluate: For now use the rendered image as SSIM reference:
                // Later we can replace this with a proper ground-truth projection.
                //----------------------------------

                auto result =
                    evaluator.evaluate(
                        cfg.name,
                        renderMask,
                        renderBoundary,
                        image,
                        image,
                        tumorPixels,
                        backgroundPixels,
                        fps);
                //store
                evaluator.addResult(
                    result);
            }

            //----------------------------------
            // save results
            //----------------------------------

            evaluator.printTable();

            evaluator.saveCSV(
                "EvaluationResults.csv");

            evaluationFinished = true;

            std::cout
                << "\nEvaluation Complete\n";
        }
        else {
            shader.setBool(
                "useBoundary",
                true);

            shader.setBool(
                "useFlair",
                true);

            shader.setBool(
                "useIllumination",
                true);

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
            glBindTexture(GL_TEXTURE_3D, flairTex.id);
            shader.setInt("flairTex", 2);

            // Back-face texture (screen aligned)
            glActiveTexture(GL_TEXTURE3);
            glBindTexture(GL_TEXTURE_2D, backTex);
            shader.setInt("backfaceTex", 3);
            shader.setVec2("screenSize", (float)winW, (float)winH);

            // Draw proxy cube for volume
            cube.draw();
        }
        //-----------------------------------
        // Present
        //-----------------------------------

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();

    return 0;
}