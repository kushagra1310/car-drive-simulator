#pragma once

#include <glm/glm.hpp>

#include <string>
#include <unordered_map>

// Thin wrapper around a linked GLSL program with a uniform-location cache.
// Owns the GL program object; move-only.
class Shader
{
public:
    // Compiles and links the program from two source files.
    // Throws std::runtime_error on I/O, compile or link failure.
    Shader(const std::string &vertexPath, const std::string &fragmentPath);
    ~Shader();

    Shader(const Shader &) = delete;
    Shader &operator=(const Shader &) = delete;
    Shader(Shader &&other) noexcept;
    Shader &operator=(Shader &&other) noexcept;

    void use() const;
    unsigned int id() const { return m_id; }

    void setBool(const std::string &name, bool value) const;
    void setInt(const std::string &name, int value) const;
    void setFloat(const std::string &name, float value) const;
    void setVec2(const std::string &name, const glm::vec2 &value) const;
    void setVec3(const std::string &name, const glm::vec3 &value) const;
    void setVec3(const std::string &name, float x, float y, float z) const;
    void setVec4(const std::string &name, const glm::vec4 &value) const;
    void setVec4(const std::string &name, float x, float y, float z, float w) const;
    void setMat3(const std::string &name, const glm::mat3 &value) const;
    void setMat4(const std::string &name, const glm::mat4 &value) const;

private:
    int uniformLocation(const std::string &name) const;

    unsigned int m_id = 0;
    mutable std::unordered_map<std::string, int> m_locationCache;
};
