#include "Mesh.h"
#include <cmath>
#include <iterator>

void generateTunnelMesh(float radius, float length, int sectors, int stacks, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices) {
    vertices.clear(); 
    indices.clear();

    float stackStep = length / stacks;
    float sectorStep = 2.0f * 3.14159265359f / sectors;

    for (int j = 0; j <= stacks; ++j) {
        float z = j * stackStep;
        float v = static_cast<float>(j) / stacks;
        for (int i = 0; i <= sectors; ++i) {
            float sectorAngle = i * sectorStep;
            float cosA = std::cos(sectorAngle);
            float sinA = std::sin(sectorAngle);
            
            Vertex vert = { 
                radius * cosA, radius * sinA, z, 
                -cosA, -sinA, 0.0f, 
                static_cast<float>(i) / sectors, v 
            };
            vertices.push_back(vert);
        }
    }
    for (int j = 0; j < stacks; ++j) {
        for (int i = 0; i < sectors; ++i) {
            unsigned int current = j * (sectors + 1) + i;
            unsigned int next = current + sectors + 1;
            indices.insert(indices.end(), { 
                current, next + 1, next, 
                current, current + 1, next + 1 }
            );
        }
    }
}

void generateCellObstacle(float radius, float height, float length, std::vector<Vertex>& vertices, std::vector<unsigned int>& indices) {
    vertices.clear(); 
    indices.clear();

    float laneAngleSpan = (2.0f * 3.14159265359f) / NUM_LANES;
    float startA = 0.0f;
    float endA = laneAngleSpan;

    float rBase = radius;          
    float rTop = radius - height;  
    float zMin = -length / 2.0f;
    float zMax = length / 2.0f;

    auto addV = [&](float r, float a, float z) {
        vertices.push_back({r * std::cos(a), r * std::sin(a), z, 0, 0, 0, 0, 0});
    };

    addV(rBase, startA, zMin); 
    addV(rBase, endA,   zMin); 
    addV(rBase, endA,   zMax); 
    addV(rBase, startA, zMax); 
    addV(rTop,  startA, zMin); 
    addV(rTop,  endA,   zMin); 
    addV(rTop,  endA,   zMax); 
    addV(rTop,  startA, zMax); 

    unsigned int ind[] = {
        3,2,6, 6,7,3,  0,1,5, 5,4,0,  0,3,7, 7,4,0,  1,2,6, 6,5,1,  4,5,6, 6,7,4,  0,1,2, 2,3,0
    };
    indices.assign(ind, ind + 36);
}

void generateBikerMesh(std::vector<Vertex>& vertices, std::vector<unsigned int>& indices) {
    vertices.clear();
    indices.clear();

    auto addBox = [&](float minX, float maxX, float minY, float maxY, float minZ, float maxZ) {
        unsigned int base = static_cast<unsigned int>(vertices.size());
        
        vertices.push_back({ minX, minY, minZ, 0, 0, 0, 0, 0 }); 
        vertices.push_back({ maxX, minY, minZ, 0, 0, 0, 0, 0 }); 
        vertices.push_back({ maxX, maxY, minZ, 0, 0, 0, 0, 0 }); 
        vertices.push_back({ minX, maxY, minZ, 0, 0, 0, 0, 0 }); 
        vertices.push_back({ minX, minY, maxZ, 0, 0, 0, 0, 0 }); 
        vertices.push_back({ maxX, minY, maxZ, 0, 0, 0, 0, 0 }); 
        vertices.push_back({ maxX, maxY, maxZ, 0, 0, 0, 0, 0 }); 
        vertices.push_back({ minX, maxY, maxZ, 0, 0, 0, 0, 0 }); 

        unsigned int boxInd[] = {
            base+0, base+1, base+2,  base+2, base+3, base+0, 
            base+5, base+4, base+7,  base+7, base+6, base+5, 
            base+4, base+0, base+3,  base+3, base+7, base+4, 
            base+1, base+5, base+6,  base+6, base+2, base+1, 
            base+3, base+2, base+6,  base+6, base+7, base+3, 
            base+4, base+5, base+1,  base+1, base+0, base+4  
        };
        indices.insert(indices.end(), std::begin(boxInd), std::end(boxInd));
    };

    addBox(-0.35f, -0.05f, -0.10f, 0.10f,  0.50f, 1.00f);
    addBox(-0.35f, -0.05f, -0.12f, 0.12f, -0.90f, -0.30f);
    addBox(-0.25f,  0.10f, -0.18f, 0.18f, -0.60f,  0.60f);
    addBox( 0.05f,  0.30f, -0.15f, 0.15f,  0.20f,  0.65f);
    addBox( 0.15f,  0.42f, -0.22f, 0.22f, -0.35f,  0.25f);
    addBox( 0.20f,  0.38f, -0.35f, 0.35f, -0.10f,  0.30f);
    addBox( 0.40f,  0.62f, -0.14f, 0.14f, -0.05f,  0.32f);
}

GLuint createMeshBuffer(const std::vector<Vertex>& vertices, const std::vector<unsigned int>& indices, GLuint& VBO, GLuint& EBO) {
    GLuint VAO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, nx));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, u));
    glEnableVertexAttribArray(2);
    
    return VAO;
}