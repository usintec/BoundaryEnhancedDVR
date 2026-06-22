#pragma once
#include <glm/glm.hpp>
#include <string>

class Shader
{
public:

    unsigned int ID;
    Shader(const char* computePath);

    Shader(const char* vertexPath,
        const char* fragmentPath);
    void setFloat(
        const std::string& name,
        float value
    );
    void setInt(
        const std::string& name,
        int value
    );
    void setVec2(
        const std::string& name,
        float x,
        float y);
    void setMat4(const std::string& name, const glm::mat4& mat);
    void setVec3(const std::string& name, float x, float y, float z);
    void setBool(
        const std::string& name,
        bool value);

    void use();
};