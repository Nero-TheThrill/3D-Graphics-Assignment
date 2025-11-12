#pragma once

#include <iostream>
const char* forwardVert = R"(
#version 460 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

uniform mat4 MVP;
uniform mat4 model;
uniform mat3 normalMatrix;

out vec3 FragPos;
out vec3 Normal;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = normalMatrix * aNormal;
    gl_Position = MVP * vec4(aPos, 1.0);
}
)";

const char* forwardFrag = R"(
#version 460 core

in vec3 FragPos;
in vec3 Normal;

uniform vec3 color;
uniform vec3 lightPos;

out vec4 outColor;

void main()
{
    vec3 N = normalize(Normal);
    vec3 L = normalize(lightPos - FragPos);

    float diff = max(dot(N, L), 0.0);

    vec3 diffuse = diff * color;
    vec3 ambient = 0.1 * color;

    vec3 result = ambient + diffuse;
    outColor = vec4(result, 1.0);
}
)";

const char* deferredFirstPassVert = R"(
#version 460 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

uniform mat4 MVP;
uniform mat4 model;
uniform mat3 normalMatrix;

out vec3 FragPos;
out vec3 Normal;

void main()
{
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = normalMatrix * aNormal;
    gl_Position = MVP * vec4(aPos, 1.0);
}
)";

const char* deferredFirstPassFrag = R"(
#version 460 core
layout (location = 0) out vec3 outPosition;
layout (location = 1) out vec3 outNormal;
layout (location = 2) out vec4 outColor;

in vec3 FragPos;
in vec3 Normal;

uniform vec3 color;

void main()
{
	outPosition = FragPos;
	outNormal = normalize(Normal);
	outColor = vec4(color,1);
}
)";

//https://30fps.net/pages/twotris/
const char* deferredSecondPassVert = R"(
#version 460 core
const vec2 verts[3] = vec2[3](
    vec2(-1.0, -1.0),
    vec2( 3.0, -1.0),
    vec2(-1.0,  3.0)
);

void main()
{
    gl_Position = vec4(verts[gl_VertexID], 0.0, 1.0);
}
)";

const char* deferredSecondPassFrag = R"(
#version 460 core

layout (binding = 0) uniform sampler2D gPosition;
layout (binding = 1) uniform sampler2D gNormal;
layout (binding = 2) uniform sampler2D gColor;

uniform vec3 lightPos;
uniform vec2 screenSize;
out vec4 outColor;

void main()
{
	vec2 uv = gl_FragCoord.xy/screenSize;

	vec3 pos = texture(gPosition,uv).xyz;
    vec3 norm = texture(gNormal,uv).xyz;
    vec3 color = texture(gColor,uv).xyz;

    if (length(pos) < 1e-5)
    {
        outColor = vec4(0,0,0, 1.0);
        return;
    }

    vec3 lightDir = normalize(lightPos - pos);
    float diff = max(dot(norm, lightDir), 0.0);

    vec3 diffuse = diff * color;
    vec3 ambient = 0.1 * color;

    vec3 result = ambient + diffuse;
    outColor = vec4(result, 1.0);
}
)";


inline GLuint CreateShader(GLenum type, const char* src)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader Compile Error:\n" << infoLog << std::endl;
    }
    return shader;
}

inline GLuint CreateShaderProgram(const char* vertexShader, const char* fragmentShader)
{
    GLuint vs = CreateShader(GL_VERTEX_SHADER, vertexShader);
    GLuint fs = CreateShader(GL_FRAGMENT_SHADER, fragmentShader);
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    return program;
}
