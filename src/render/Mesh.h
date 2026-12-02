#pragma once

#include <glm/glm.hpp>

#include <vector>

struct Vertex
{
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoords;
};

// CPU-side geometry, produced by the generators in Geometry.h.
struct MeshData
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
};

// Indexed triangle mesh uploaded to the GPU. Owns its VAO/VBO/EBO; move-only.
class Mesh
{
public:
    explicit Mesh(const MeshData &data);
    ~Mesh();

    Mesh(const Mesh &) = delete;
    Mesh &operator=(const Mesh &) = delete;
    Mesh(Mesh &&other) noexcept;
    Mesh &operator=(Mesh &&other) noexcept;

    void draw() const;

private:
    void release();

    unsigned int m_vao = 0;
    unsigned int m_vbo = 0;
    unsigned int m_ebo = 0;
    int m_indexCount = 0;
};
