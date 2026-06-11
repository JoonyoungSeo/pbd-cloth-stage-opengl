#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <filesystem>
#include <string>
#include <unordered_map>

class Shader {
public:
    Shader() = default;
    Shader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath);
    ~Shader();

    Shader(const Shader&) = delete;
    Shader& operator=(const Shader&) = delete;

    Shader(Shader&& other) noexcept;
    Shader& operator=(Shader&& other) noexcept;

    void use() const;
    GLuint id() const { return programId_; }

    void setMat4(const std::string& name, const glm::mat4& value) const;
    void setMat3(const std::string& name, const glm::mat3& value) const;
    void setVec3(const std::string& name, const glm::vec3& value) const;
    void setFloat(const std::string& name, float value) const;

private:
    GLuint programId_ = 0;
    mutable std::unordered_map<std::string, GLint> uniformCache_;

    static std::string readTextFile(const std::filesystem::path& path);
    static GLuint compileShader(GLenum type, const std::string& source, const std::filesystem::path& path);
    GLint uniformLocation(const std::string& name) const;
};
