#pragma once
#include <glad/gl.h>
#include <glm/glm.hpp>
#include <string>

class Shader {
public:
    bool loadFromFiles(const std::string& vertPath, const std::string& fragPath);
    bool loadFromFiles(const std::string& vertPath,
                       const std::string& tescPath,
                       const std::string& tesePath,
                       const std::string& fragPath);
    void use() const;
    void destroy();

    GLuint getProgram() const { return program; }

    void setInt(const char* name, int value) const;
    void setFloat(const char* name, float value) const;
    void setVec2(const char* name, const glm::vec2& value) const;
    void setVec3(const char* name, const glm::vec3& value) const;
    void setVec4(const char* name, const glm::vec4& value) const;
    void setVec4Array(const char* name, const glm::vec4* values, int count) const;
    void setMat3(const char* name, const glm::mat3& value) const;
    void setMat4(const char* name, const glm::mat4& value) const;

private:
    GLuint compileShader(GLenum type, const std::string& source, const std::string& label);
    std::string readFile(const std::string& path);

    GLuint program = 0;
};
