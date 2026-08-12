#pragma once

#include <glad/glad.h>
#include <vector>

const int NUM_LANES = 18;

struct Vertex {
    float x, y, z;
    float nx, ny, nz;
    float u, v;
};

void generateTunnelMesh(float radius, float length, int sectors, int stacks, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices);
void generateCellObstacle(float radius, float height, float length, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices);
void generateBikerMesh(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices);
GLuint createMeshBuffer(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, GLuint& VBO, GLuint& EBO);