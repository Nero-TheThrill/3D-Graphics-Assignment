#define DEFERREDs

#define GLAD_GL_IMPLEMENTATION

#include "glad/gl.h"
#include "glfw3/glfw3.h"

#include "shaders.hpp"
#include "camera.hpp"
#include "util.hpp"
#include "vertices.hpp"

int main()
{
    //---Generate window & Compile shader----------------------------------------------------------------------------//
    //                                                                                                               //
	if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(width, height, "Deferred Shading", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }

    glfwMakeContextCurrent(window);
    if (!gladLoadGL(glfwGetProcAddress)) return -1;


    buildPosData();
    buildColorData();

#ifdef DEFERRED
    GLuint firstPassShader = CreateShaderProgram(deferredFirstPassVert, deferredFirstPassFrag);
    GLuint secondPassShader = CreateShaderProgram(deferredSecondPassVert, deferredSecondPassFrag);
#endif
    GLuint forwardShader = CreateShaderProgram(forwardVert, forwardFrag);
    //---------------------------------------------------------------------------------------------------------------//



    //---VAO & VBO Setup---------------------------------------------------------------------------------------------//
	//                                                                                                               //
    GLuint vao, vbo, ebo;
    glCreateVertexArrays(1, &vao);
    glCreateBuffers(1, &vbo);
    glCreateBuffers(1, &ebo);

    glNamedBufferData(vbo, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glNamedBufferData(ebo, sizeof(indices), indices, GL_STATIC_DRAW);

    glBindVertexArray(vao);
    glVertexArrayElementBuffer(vao, ebo);
    glVertexArrayVertexBuffer(vao, 0, vbo, 0, 6 * sizeof(float));
    glEnableVertexArrayAttrib(vao, 0);
    glEnableVertexArrayAttrib(vao, 1);
    glVertexArrayAttribFormat(vao, 0, 3, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribFormat(vao, 1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float));
    glVertexArrayAttribBinding(vao, 0, 0);
    glVertexArrayAttribBinding(vao, 1, 0);

    GLuint icoVao, icoVbo, icoEbo;
    glCreateVertexArrays(1, &icoVao);
    glCreateBuffers(1, &icoVbo);
    glCreateBuffers(1, &icoEbo);

    glNamedBufferData(icoVbo, sizeof(icosahedronVertices), icosahedronVertices, GL_STATIC_DRAW);
    glNamedBufferData(icoEbo, sizeof(icosahedronIndices), icosahedronIndices, GL_STATIC_DRAW);

    glBindVertexArray(icoVao);
    glVertexArrayElementBuffer(icoVao, icoEbo);
    glVertexArrayVertexBuffer(icoVao, 0, icoVbo, 0, 6 * sizeof(float));
    glEnableVertexArrayAttrib(icoVao, 0);
    glEnableVertexArrayAttrib(icoVao, 1);
    glVertexArrayAttribFormat(icoVao, 0, 3, GL_FLOAT, GL_FALSE, 0);
    glVertexArrayAttribFormat(icoVao, 1, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float));
    glVertexArrayAttribBinding(icoVao, 0, 0);
    glVertexArrayAttribBinding(icoVao, 1, 0);
    //---------------------------------------------------------------------------------------------------------------//


#ifdef DEFERRED
    //---Framebuffer & GBuffer Setup---------------------------------------------------------------------------------//
    //                                                                                                               //
    GLuint fullScreenVAO;
    glCreateVertexArrays(1, &fullScreenVAO);

    GLuint fbo, rbo;
    GLuint gBuffers[3];

    for (int i = 0; i < 3; i++)
    {
        glCreateTextures(GL_TEXTURE_2D, 1, &gBuffers[i]);
        glTextureStorage2D(gBuffers[i], 1, i==2 ? GL_RGB8 : GL_RGB16F, width, height);
        glTextureParameteri(gBuffers[i], GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTextureParameteri(gBuffers[i], GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTextureParameteri(gBuffers[i], GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTextureParameteri(gBuffers[i], GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    }

    GLenum buffers[3] = { GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1, GL_COLOR_ATTACHMENT2 };

    glCreateFramebuffers(1, &fbo);
    glCreateRenderbuffers(1, &rbo);
    glNamedRenderbufferStorage(rbo, GL_DEPTH_COMPONENT24, width, height);
    glNamedFramebufferRenderbuffer(fbo, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, rbo);
    glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT0, gBuffers[0], 0);
    glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT1, gBuffers[1], 0);
    glNamedFramebufferTexture(fbo, GL_COLOR_ATTACHMENT2, gBuffers[2], 0);
    glNamedFramebufferDrawBuffers(fbo, 3, buffers);
    if (glCheckNamedFramebufferStatus(fbo, GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        return -1;
    }
    //---------------------------------------------------------------------------------------------------------------//
#endif


    while (!glfwWindowShouldClose(window))
    {
        processInput(window);
#ifdef DEFERRED
        //---First Pass--------------------------------------------------------------------------------------------------//
		//                                                                                                               //
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);

        glViewport(0, 0, width, height);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


        glUseProgram(firstPassShader);
        glBindVertexArray(icoVao);

        float time = static_cast<float>(glfwGetTime());

        glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
        glm::mat4 proj = glm::perspective(glm::radians(45.0f),
            static_cast<float>(width) / static_cast<float>(height),
            0.1f, 100.0f);

        for (int i = 0; i < objCount; i++)
        {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), positions[i]);
            model = glm::rotate(model, time + 0.1f * i, glm::vec3(0, 1, 0));
            model = glm::scale(model, glm::vec3(0.1f));

            glm::mat4 mvp = proj * view * model;

            //https://learnopengl.com/Lighting/Basic-Lighting
            glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(model)));

            glUniformMatrix3fv(glGetUniformLocation(firstPassShader, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMat));
            glUniformMatrix4fv(glGetUniformLocation(firstPassShader, "MVP"), 1, GL_FALSE, glm::value_ptr(mvp));
            glUniformMatrix4fv(glGetUniformLocation(firstPassShader, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glUniform3f(glGetUniformLocation(firstPassShader, "color"),colors[i].r, colors[i].g, colors[i].b);

            glDrawElements(GL_TRIANGLES, 60, GL_UNSIGNED_INT, 0);
        }
        //---------------------------------------------------------------------------------------------------------------//


    	//---Second Pass-------------------------------------------------------------------------------------------------//
        //                                                                                                               //
        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);

    	glUseProgram(secondPassShader);
        glBindTextureUnit(0, gBuffers[0]);
        glBindTextureUnit(1, gBuffers[1]);
        glBindTextureUnit(2, gBuffers[2]);
        glUniform1i(glGetUniformLocation(secondPassShader, "gPosition"), 0);
        glUniform1i(glGetUniformLocation(secondPassShader, "gNormal"), 1);
        glUniform1i(glGetUniformLocation(secondPassShader, "gColor"), 2);
        glUniform3f(glGetUniformLocation(secondPassShader, "lightPos"), 0, 0, 10);
        glUniform2f(glGetUniformLocation(secondPassShader, "screenSize"), width, height);

        //https://30fps.net/pages/twotris/
        glBindVertexArray(fullScreenVAO);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        //---------------------------------------------------------------------------------------------------------------//


    	//---Blit--------------------------------------------------------------------------------------------------------//
        //                                                                                                               //
        glBindFramebuffer(GL_READ_FRAMEBUFFER, fbo);
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, 0);
        glBlitFramebuffer(
            0, 0, width, height,
            0, 0, width, height, 
            GL_DEPTH_BUFFER_BIT, 
            GL_NEAREST
        );
        //---------------------------------------------------------------------------------------------------------------//


        //---Forward Pass------------------------------------------------------------------------------------------------//
        //                                                                                                               //
        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);

    	glUseProgram(forwardShader);
        glBindVertexArray(vao);

        glUniform3f(glGetUniformLocation(forwardShader, "lightPos"), 0.0f, 0.0f, 10.0f);

        for (int i = 0; i < objCount; i++)
        {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), icoPositions[i]);
            model = glm::rotate(model, time + 0.1f * i, glm::vec3(0, 1, 0));
            model = glm::scale(model, glm::vec3(0.1f, 0.3f, 0.3f));

            glm::mat4 mvp = proj * view * model;

            //https://learnopengl.com/Lighting/Basic-Lighting
            glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(model)));

            glUniformMatrix3fv(glGetUniformLocation(forwardShader, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMat));
            glUniformMatrix4fv(glGetUniformLocation(forwardShader, "MVP"), 1, GL_FALSE, glm::value_ptr(mvp));
            glUniformMatrix4fv(glGetUniformLocation(forwardShader, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glUniform3f(glGetUniformLocation(forwardShader, "color"),
                icoColors[i].r, icoColors[i].g, icoColors[i].b);

            glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
        }
        //---------------------------------------------------------------------------------------------------------------//
#else
		//---Forward Pass------------------------------------------------------------------------------------------------//
		//                                                                                                               //
		float time = static_cast<float>(glfwGetTime());
		glm::mat4 view = glm::lookAt(cameraPos, cameraPos + cameraFront, cameraUp);
		glm::mat4 proj = glm::perspective(glm::radians(45.0f),
		    static_cast<float>(width) / static_cast<float>(height),
		    0.1f, 100.0f);

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_CULL_FACE);
        glCullFace(GL_BACK);
        glFrontFace(GL_CCW);

        glViewport(0, 0, width, height);
        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(forwardShader);
        glBindVertexArray(vao);



        glUniform3f(glGetUniformLocation(forwardShader, "lightPos"), 0.0f, 0.0f, 10.0f);

        for (int i = 0; i < objCount; i++)
        {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), positions[i]);
            model = glm::rotate(model, time + 0.1f * i, glm::vec3(0, 1, 0));
            model = glm::scale(model, glm::vec3(0.1f, 0.3f, 0.3f));

            glm::mat4 mvp = proj * view * model;

            //https://learnopengl.com/Lighting/Basic-Lighting
            glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(model)));

            glUniformMatrix3fv(glGetUniformLocation(forwardShader, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMat));
            glUniformMatrix4fv(glGetUniformLocation(forwardShader, "MVP"), 1, GL_FALSE, glm::value_ptr(mvp));
            glUniformMatrix4fv(glGetUniformLocation(forwardShader, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glUniform3f(glGetUniformLocation(forwardShader, "color"),
                colors[i].r, colors[i].g, colors[i].b);

            glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
        }


        glBindVertexArray(icoVao);

        for (int i = 0; i < objCount; i++)
        {
            glm::mat4 model = glm::translate(glm::mat4(1.0f), icoPositions[i]);
            model = glm::rotate(model, time + 0.1f * i, glm::vec3(0, 1, 0));
            model = glm::scale(model, glm::vec3(0.1f));

            glm::mat4 mvp = proj * view * model;

            //https://learnopengl.com/Lighting/Basic-Lighting
            glm::mat3 normalMat = glm::transpose(glm::inverse(glm::mat3(model)));

            glUniformMatrix3fv(glGetUniformLocation(forwardShader, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMat));
            glUniformMatrix4fv(glGetUniformLocation(forwardShader, "MVP"), 1, GL_FALSE, glm::value_ptr(mvp));
            glUniformMatrix4fv(glGetUniformLocation(forwardShader, "model"), 1, GL_FALSE, glm::value_ptr(model));
            glUniform3f(glGetUniformLocation(forwardShader, "color"), icoColors[i].r, icoColors[i].g, icoColors[i].b);

            glDrawElements(GL_TRIANGLES, 60, GL_UNSIGNED_INT, 0);
        }
        //---------------------------------------------------------------------------------------------------------------//
#endif

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}
