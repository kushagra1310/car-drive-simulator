#include "render/Shader.h"

#include <glad/glad.h>
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace
{
std::string readFile(const std::string &path)
{
    std::ifstream file(path);
    if (!file)
        throw std::runtime_error("Cannot open shader file: " + path);
    std::stringstream ss;
    ss << file.rdbuf();
    return ss.str();
}

unsigned int compileStage(GLenum stage, const std::string &source, const std::string &label)
{
    unsigned int shader = glCreateShader(stage);
    const char *src = source.c_str();
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    int ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        glDeleteShader(shader);
        throw std::runtime_error("Shader compile error (" + label + "):\n" + log);
    }
    return shader;
}
} // namespace

Shader::Shader(const std::string &vertexPath, const std::string &fragmentPath)
{
    unsigned int vs = compileStage(GL_VERTEX_SHADER, readFile(vertexPath), vertexPath);
    unsigned int fs = 0;
    try
    {
        fs = compileStage(GL_FRAGMENT_SHADER, readFile(fragmentPath), fragmentPath);
    }
    catch (...)
    {
        glDeleteShader(vs);
        throw;
    }

    m_id = glCreateProgram();
    glAttachShader(m_id, vs);
    glAttachShader(m_id, fs);
    glLinkProgram(m_id);
    glDeleteShader(vs);
    glDeleteShader(fs);

    int ok = 0;
    glGetProgramiv(m_id, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        char log[1024];
        glGetProgramInfoLog(m_id, sizeof(log), nullptr, log);
        glDeleteProgram(m_id);
        m_id = 0;
        throw std::runtime_error(std::string("Shader link error:\n") + log);
    }
}

Shader::~Shader()
{
    if (m_id)
        glDeleteProgram(m_id);
}

Shader::Shader(Shader &&other) noexcept
    : m_id(other.m_id), m_locationCache(std::move(other.m_locationCache))
{
    other.m_id = 0;
}

Shader &Shader::operator=(Shader &&other) noexcept
{
    if (this != &other)
    {
        if (m_id)
            glDeleteProgram(m_id);
        m_id = other.m_id;
        m_locationCache = std::move(other.m_locationCache);
        other.m_id = 0;
    }
    return *this;
}

void Shader::use() const { glUseProgram(m_id); }

int Shader::uniformLocation(const std::string &name) const
{
    auto it = m_locationCache.find(name);
    if (it != m_locationCache.end())
        return it->second;

    int location = glGetUniformLocation(m_id, name.c_str());
    if (location == -1)
        std::cerr << "Warning: uniform '" << name << "' doesn't exist or is optimized out\n";
    m_locationCache.emplace(name, location);
    return location;
}

void Shader::setBool(const std::string &name, bool value) const { glUniform1i(uniformLocation(name), value ? 1 : 0); }
void Shader::setInt(const std::string &name, int value) const { glUniform1i(uniformLocation(name), value); }
void Shader::setFloat(const std::string &name, float value) const { glUniform1f(uniformLocation(name), value); }
void Shader::setVec2(const std::string &name, const glm::vec2 &v) const { glUniform2fv(uniformLocation(name), 1, glm::value_ptr(v)); }
void Shader::setVec3(const std::string &name, const glm::vec3 &v) const { glUniform3fv(uniformLocation(name), 1, glm::value_ptr(v)); }
void Shader::setVec3(const std::string &name, float x, float y, float z) const { glUniform3f(uniformLocation(name), x, y, z); }
void Shader::setVec4(const std::string &name, const glm::vec4 &v) const { glUniform4fv(uniformLocation(name), 1, glm::value_ptr(v)); }
void Shader::setVec4(const std::string &name, float x, float y, float z, float w) const { glUniform4f(uniformLocation(name), x, y, z, w); }
void Shader::setMat3(const std::string &name, const glm::mat3 &m) const { glUniformMatrix3fv(uniformLocation(name), 1, GL_FALSE, glm::value_ptr(m)); }
void Shader::setMat4(const std::string &name, const glm::mat4 &m) const { glUniformMatrix4fv(uniformLocation(name), 1, GL_FALSE, glm::value_ptr(m)); }
