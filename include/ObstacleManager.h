#pragma once

#include <vector>

struct Obstacle { 
    float z; 
    float currentLane; 
    int baseLane;
    float length; 
    bool isMoving;     
    float moveSpeed;
    float moveRange;
    float hue; 
};

class ObstacleManager {
public:
    std::vector<Obstacle> activeObstacles;
    float spawnDistance = 220.0f;
    int lastSpawnedChunk = -1;

    void reset();
    float pseudoRandom(int chunkId);
    void update(float playerAbsoluteZ, float time);
    bool checkCollision(float playerAbsoluteZ, int playerLane) const;
};