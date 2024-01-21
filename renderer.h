#ifndef RENDERER_H
#define RENDERER_H

#include <glad/glad.h>

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <OpenImageIO/imageio.h>
#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/strutil.h>

#include "shader.h"
#include "model.h"

#include <string>
#include <vector>
#include <iostream>
#include <sstream>
#include <iomanip>

class Renderer {
private:
    unsigned int size_x, size_y;
    static const int channels = 4;
    // GLuint rbo;

    // Quad object that fills whole screen, for use with render textures
    const float fullscreenQuad[24] = {
        // positions   // texCoords
         1.0f, -1.0f,  1.0f, 0.0f,
        -1.0f, -1.0f,  0.0f, 0.0f,
        -1.0f,  1.0f,  0.0f, 1.0f,

         1.0f,  1.0f,  1.0f, 1.0f,
         1.0f, -1.0f,  1.0f, 0.0f,
        -1.0f,  1.0f,  0.0f, 1.0f
    };
    unsigned int quadVAO, quadVBO;

public:
    Shader& shader;
    Shader& sshader;
    GLuint fbo;
    GLuint tex;
    
    Renderer(Shader& s, unsigned int x, unsigned int y, Shader& screen): size_x(x), size_y(y), shader(s), sshader(screen) {
        // Create and bind frame buffer
        glGenFramebuffers(1, &fbo);
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glEnable(GL_DEPTH_TEST);

        // Create frame buffer texture and attach to FBO
        glGenTextures(1, &tex);
        glBindTexture(GL_TEXTURE_2D, tex);

        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, size_x, size_y, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);

        // // Create render buffer
        // glGenRenderbuffers(1, &rbo);
        // glBindRenderbuffer(GL_RENDERBUFFER, rbo);
        // glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, size_x, size_y);
        // glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

        // Check init
        auto fboStatus = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (fboStatus != GL_FRAMEBUFFER_COMPLETE)
            std::cout << "ERROR::FRAMEBUFFER::" << fboStatus << std::endl;

        // Prep full screen renderer
        // Screen quad
        glGenVertexArrays(1, &quadVAO);
        glGenBuffers(1, &quadVBO);
        glBindVertexArray(quadVAO);
        glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(fullscreenQuad), &fullscreenQuad, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); // Set position
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(1); // Set UV coords
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

        sshader.use();
        glUniform1i(glGetUniformLocation(sshader.ID, "screenTexture"), 0);
    }

    ~Renderer() {
        // Release the frame buffer
        glDeleteFramebuffers(1, &fbo);
        // Release the texture
        glDeleteTextures(1, &tex);
    }

    void renderWindow(Shader& s, unsigned int x, unsigned int y) {
        // Render framebuffer to screen
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, x, y);
        s.use();
        glBindVertexArray(quadVAO);
        glDisable(GL_DEPTH_TEST);
        glBindTexture(GL_TEXTURE_2D, tex);
        glDrawArrays(GL_TRIANGLES, 0, 6);
    }
    
    void renderSpin(const int numFrames, const std::string filename, Model& model) {
        
        // Find the position of the last dot in the filename
        size_t dotPos = filename.find_last_of(".");
        // Split the filename into the name and extension
        std::string name = filename.substr(0, dotPos);
        std::string extension = filename.substr(dotPos);

        // Calculate the rotation angle for each frame
        float rotationAngle = 360.0f / numFrames;

        for (int i = 0; i < numFrames; i++) {
            // Create a new stringstream
            std::stringstream ss;
            // Add the name, a four-digit counter, and the extension to the stringstream
            ss << name << std::setfill('0') << std::setw(4) << i << extension;
            // Get the new filename from the stringstream
            std::string newFilename = ss.str();

            // Rotate the model
            glm::mat4 scene = glm::mat4(1.0f);
            scene = glm::rotate(scene, glm::radians(i * rotationAngle), glm::vec3(0.0f, 1.0f, 0.0f));

            // Render commands
            glBindFramebuffer(GL_FRAMEBUFFER, fbo);
            glViewport(0, 0, size_x, size_y);
            glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            glEnable(GL_DEPTH_TEST);
            shader.use();

            // Send transforms to shader
            int modelLoc = glGetUniformLocation(shader.ID, "model");
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(scene));

            model.Draw(shader);

            // Call the writeFrame function with the new filename
            writeFrame(newFilename);
        }
    }

    void writeFrame(const std::string& filename) {
        // Create array to hold pixel data
        unsigned char pixels[size_x*size_y*channels]; // 4 channels for RGBA
        
        // Bind FBO and read to array
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glReadPixels(0, 0, size_x, size_y, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    
        // Calculate scanline size
        int scanlinesize = size_x*channels*sizeof(char);

        // Write to file using OIIO
        OIIO::ImageSpec spec(size_x, size_y, channels, OIIO::TypeDesc::UINT8);
        OIIO::ImageBuf buf(spec, (char *)pixels+(size_y -1)*scanlinesize, OIIO::AutoStride, -scanlinesize, OIIO::AutoStride);
        buf.write(filename);
    }
};

#endif