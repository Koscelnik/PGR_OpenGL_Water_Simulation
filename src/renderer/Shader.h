#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <string>

class Shader {
public:
    bool loadFromFiles(const std::string& vertPath, const std::string& fragPath);
    void use() const;
    void destroy();

    GLuint getProgram() const { return program; }

    void setInt(const char* name, int value) const;
    void setFloat(const char* name, float value) const;
    void setVec3(const char* name, const glm::vec3& value) const;
    void setMat3(const char* name, const glm::mat3& value) const;
    void setMat4(const char* name, const glm::mat4& value) const;

private:
    GLuint compileShader(GLenum type, const std::string& source);
    std::string readFile(const std::string& path);

    GLuint program = 0;
};
