#include <iostream>
#define GLAD_GL_IMPLEMENTATION
#include "glad/gl.h"
#include "glfw3/glfw3.h"
#include "glm/glm.hpp"
int main()
{
    GLFWwindow* window;
    if (!glfwInit())
    {
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 6);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    window = glfwCreateWindow(1280, 720, "3D Graphics", nullptr, nullptr);
    if (!window)
    {
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGL(glfwGetProcAddress))
    {
        return -1;
    }

    glViewport(0, 0, 1280, 720);


    glEnable(GL_DEBUG_OUTPUT);
    glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
    glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION,
        0, nullptr, GL_FALSE);
    glDebugMessageCallback(
        [](GLenum /*src*/, GLenum type, GLuint id, GLenum severity, GLsizei, const GLchar* msg, const void*) {
            if (severity == GL_DEBUG_SEVERITY_NOTIFICATION) return;
            if (type == GL_DEBUG_TYPE_OTHER) return;
            if (severity == GL_DEBUG_SEVERITY_HIGH) { std::cout << std::string("[GL] ") + msg << std::endl; }
            else if (severity == GL_DEBUG_SEVERITY_MEDIUM) { std::cout << std::string("[GL] ") + msg << std::endl; }
            else { std::cout << std::string("[GL] ") + msg << std::endl; }
        }, nullptr);


    while (1)
    {
        glfwPollEvents();

        glClearColor(0,0,1,1);
        glClear(GL_COLOR_BUFFER_BIT);



        glfwSwapBuffers(window);
    }
	return 0;
}