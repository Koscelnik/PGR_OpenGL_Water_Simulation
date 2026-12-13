#include "renderer/Shader.h"
#include <glm/gtc/type_ptr.hpp>
#include <fstream>
#include <sstream>
#include <cstdio>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#elif defined(__linux__)
#include <unistd.h>
#endif

static std::string getExecutableDir() {
#ifdef _WIN32
    char buf[MAX_PATH];
    DWORD len = GetModuleFileNameA(nullptr, buf, MAX_PATH);
    if (len == 0 || len >= MAX_PATH) return "";
    std::string full(buf, len);
    size_t pos = full.find_last_of("\\/");
    return (pos != std::string::npos) ? full.substr(0, pos) : "";
#elif defined(__linux__)
    char buf[4096];
    ssize_t len = readlink("/proc/self/exe", buf, sizeof(buf) - 1);
    if (len <= 0) return "";
    std::string full(buf, static_cast<size_t>(len));
    size_t pos = full.find_last_of('/');
    return (pos != std::string::npos) ? full.substr(0, pos) : "";
#else
    return "";
#endif
}

std::string Shader::readFile(const std::string& path) {
    const std::string exeDir = getExecutableDir();
    std::vector<std::string> candidates;
    candidates.push_back(path);
    if (!exeDir.empty()) {
        candidates.push_back(exeDir + "/" + path);
        candidates.push_back(exeDir + "/../" + path);
        candidates.push_back(exeDir + "/../../" + path);
    }
    candidates.push_back("../" + path);
    candidates.push_back("../../" + path);

    for (const auto& candidate : candidates) {
        std::ifstream file(candidate);
        if (file.is_open()) {
            std::stringstream ss;
            ss << file.rdbuf();
            return ss.str();
        }
    }

    fprintf(stderr, "Failed to open shader file: %s (exeDir: %s)\n",
            path.c_str(), exeDir.empty() ? "<unknown>" : exeDir.c_str());
    fprintf(stderr, "Make sure the 'shaders/' folder is extracted next to WaterSim.exe.\n");
    fflush(stderr);
    return "";
}

GLuint Shader::compileShader(GLenum type, const std::string& source, const std::string& label) {
    GLuint shader = glCreateShader(type);
    const char* src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[1024];
        glGetShaderInfoLog(shader, 1024, nullptr, log);
        fprintf(stderr, "Shader compilation error (%s):\n%s\n", label.c_str(), log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool Shader::loadFromFiles(const std::string& vertPath, const std::string& fragPath) {
    std::string vertSrc = readFile(vertPath);
    std::string fragSrc = readFile(fragPath);
    if (vertSrc.empty() || fragSrc.empty()) return false;

    GLuint vert = compileShader(GL_VERTEX_SHADER, vertSrc, vertPath);
    GLuint frag = compileShader(GL_FRAGMENT_SHADER, fragSrc, fragPath);
    if (!vert || !frag) {
        if (vert) glDeleteShader(vert);
        if (frag) glDeleteShader(frag);
        return false;
    }

    program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char log[1024];
        glGetProgramInfoLog(program, 1024, nullptr, log);
        fprintf(stderr, "Shader link error (%s + %s):\n%s\n", vertPath.c_str(), fragPath.c_str(), log);
        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vert);
    glDeleteShader(frag);
    return program != 0;
}

bool Shader::loadFromFiles(const std::string& vertPath,
                           const std::string& tescPath,
                           const std::string& tesePath,
                           const std::string& fragPath) {
    std::string vertSrc = readFile(vertPath);
    std::string tescSrc = readFile(tescPath);
    std::string teseSrc = readFile(tesePath);
    std::string fragSrc = readFile(fragPath);
    if (vertSrc.empty() || tescSrc.empty() || teseSrc.empty() || fragSrc.empty()) return false;

    GLuint vert = compileShader(GL_VERTEX_SHADER, vertSrc, vertPath);
    GLuint tesc = compileShader(GL_TESS_CONTROL_SHADER, tescSrc, tescPath);
    GLuint tese = compileShader(GL_TESS_EVALUATION_SHADER, teseSrc, tesePath);
    GLuint frag = compileShader(GL_FRAGMENT_SHADER, fragSrc, fragPath);
    if (!vert || !tesc || !tese || !frag) {
        if (vert) glDeleteShader(vert);
        if (tesc) glDeleteShader(tesc);
        if (tese) glDeleteShader(tese);
        if (frag) glDeleteShader(frag);
        return false;
    }

    program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, tesc);
    glAttachShader(program, tese);
    glAttachShader(program, frag);
    glLinkProgram(program);

    GLint success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char log[1024];
        glGetProgramInfoLog(program, 1024, nullptr, log);
        fprintf(stderr, "Shader link error (%s):\n%s\n", vertPath.c_str(), log);
        glDeleteProgram(program);
        program = 0;
    }

    glDeleteShader(vert);
    glDeleteShader(tesc);
    glDeleteShader(tese);
    glDeleteShader(frag);
    return program != 0;
}

void Shader::use() const {
    glUseProgram(program);
}

void Shader::destroy() {
    if (program) {
        glDeleteProgram(program);
        program = 0;
    }
}

void Shader::setInt(const char* name, int value) const {
    glUniform1i(glGetUniformLocation(program, name), value);
}

void Shader::setFloat(const char* name, float value) const {
    glUniform1f(glGetUniformLocation(program, name), value);
}

void Shader::setVec2(const char* name, const glm::vec2& value) const {
    glUniform2fv(glGetUniformLocation(program, name), 1, glm::value_ptr(value));
}

void Shader::setVec3(const char* name, const glm::vec3& value) const {
    glUniform3fv(glGetUniformLocation(program, name), 1, glm::value_ptr(value));
}

void Shader::setVec4(const char* name, const glm::vec4& value) const {
    glUniform4fv(glGetUniformLocation(program, name), 1, glm::value_ptr(value));
}

void Shader::setVec4Array(const char* name, const glm::vec4* values, int count) const {
    if (count <= 0 || !values) return;
    GLint loc = glGetUniformLocation(program, name);
    if (loc == -1) {
        std::string firstElem = std::string(name) + "[0]";
        loc = glGetUniformLocation(program, firstElem.c_str());
    }
    if (loc != -1) {
        glUniform4fv(loc, count, glm::value_ptr(values[0]));
    }
}

void Shader::setMat3(const char* name, const glm::mat3& value) const {
    glUniformMatrix3fv(glGetUniformLocation(program, name), 1, GL_FALSE, glm::value_ptr(value));
}

void Shader::setMat4(const char* name, const glm::mat4& value) const {
    glUniformMatrix4fv(glGetUniformLocation(program, name), 1, GL_FALSE, glm::value_ptr(value));
}
