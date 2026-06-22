#include "../include/Shader.h"
#include <glm/glm.hpp>
#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <iostream>

static void checkCompileErrors(unsigned int object, const std::string& type)
{
    int success;
    char infoLog[1024];

    if (type != "PROGRAM")
    {
        glGetShaderiv(object, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            glGetShaderInfoLog(object, 1024, NULL, infoLog);
            std::cerr << "ERROR::SHADER_COMPILATION_ERROR of type: "
                << type << "\n"
                << infoLog << "\n";
        }
    }
    else
    {
        glGetProgramiv(object, GL_LINK_STATUS, &success);
        if (!success)
        {
            glGetProgramInfoLog(object, 1024, NULL, infoLog);
            std::cerr << "ERROR::PROGRAM_LINKING_ERROR of type: "
                << type << "\n"
                << infoLog << "\n";
        }
    }
}

Shader::Shader(const char* vertexPath,
    const char* fragmentPath)
{
    std::ifstream vFile(vertexPath);
    std::ifstream fFile(fragmentPath);

    std::stringstream vStream;
    std::stringstream fStream;

    vStream << vFile.rdbuf();
    fStream << fFile.rdbuf();

    std::string vCode = vStream.str();
    std::string fCode = fStream.str();

    const char* vShaderCode = vCode.c_str();
    const char* fShaderCode = fCode.c_str();

    unsigned int vertex;
    unsigned int fragment;

    // Vertex shader
    vertex = glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(vertex,
        1,
        &vShaderCode,
        NULL);

    glCompileShader(vertex);
    checkCompileErrors(vertex, "VERTEX");

    // Fragment shader
    fragment = glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(fragment,
        1,
        &fShaderCode,
        NULL);

    glCompileShader(fragment);
    checkCompileErrors(fragment, "FRAGMENT");

    // Program
    ID = glCreateProgram();

    glAttachShader(ID, vertex);
    glAttachShader(ID, fragment);

    glLinkProgram(ID);
    checkCompileErrors(ID, "PROGRAM");

    glDeleteShader(vertex);
    glDeleteShader(fragment);
}

Shader::Shader(const char* computePath)
{
    std::ifstream cShaderFile;
    cShaderFile.open(computePath);

    std::stringstream cShaderStream;
    cShaderStream << cShaderFile.rdbuf();

    std::string cCode =
        cShaderStream.str();

    const char* cShaderCode =
        cCode.c_str();

    GLuint compute;

    compute =
        glCreateShader(GL_COMPUTE_SHADER);

    glShaderSource(
        compute,
        1,
        &cShaderCode,
        NULL
    );

    glCompileShader(compute);

    ID = glCreateProgram();

    glAttachShader(ID, compute);

    glLinkProgram(ID);

    glDeleteShader(compute);
}
void Shader::setFloat(
    const std::string& name,
    float value)
{
    glUniform1f(
        glGetUniformLocation(
            ID,
            name.c_str()
        ),
        value
    );
}
void Shader::setInt(
    const std::string& name,
    int value)
{
    glUniform1i(
        glGetUniformLocation(ID, name.c_str()),
        value
    );
}
void Shader::setVec2(
    const std::string& name,
    float x,
    float y)
{
    glUniform2f(
        glGetUniformLocation(ID, name.c_str()),
        x,
        y
    );
}
void Shader::setMat4(
    const std::string& name,
    const glm::mat4& mat)
{
    glUniformMatrix4fv(
        glGetUniformLocation(ID, name.c_str()),
        1,
        GL_FALSE,
        glm::value_ptr(mat)
    );
}
void Shader::setVec3(const std::string& name, float x, float y, float z)
{
    glUniform3f(glGetUniformLocation(ID, name.c_str()), x, y, z);
}
void Shader::setBool(
    const std::string& name,
    bool value)
{
    glUniform1i(
        glGetUniformLocation(
            ID,
            name.c_str()),
        (int)value);
}
void Shader::use()
{
    glUseProgram(ID);
}