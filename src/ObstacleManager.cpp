#include "ObstacleManager.h"
#include "Mesh.h"
#include <cmath>
#include <algorithm>

void ObstacleManager::reset() {
    activeObstacles.clear(); 
    lastSpawnedChunk = -1; 
}

float ObstacleManager::pseudoRandom(int chunkId) {
    float n = std::sin(chunkId * 12.9898f) * 43758.5453f;
    return n - std::floor(n);
}

void ObstacleManager::update(float playerAbsoluteZ, float time) {
    int targetChunk = static_cast<int>((playerAbsoluteZ + spawnDistance) / 20.0f);
    float difficulty = std::min(1.0f, playerAbsoluteZ / 1000.0f);

    for (int i = lastSpawnedChunk + 1; i <= targetChunk; ++i) {
        float randVal = pseudoRandom(i);
        float spawnThreshold = 0.35f + (difficulty * 0.45f);

        if (randVal < spawnThreshold) {
            float patternType = pseudoRandom(i + 42);
            float chunkHue = pseudoRandom(i + 7777); 
            
            if (patternType < 0.65f) {
                float wRand = pseudoRandom(i + 1337);
                int width = 1;
                if (wRand > 0.7f && wRand <= 0.9f) width = 2;
                else if (wRand > 0.9f) width = 3;

                int startLane = static_cast<int>(pseudoRandom(i + 999) * NUM_LANES);
                bool moving = (pseudoRandom(i + 888) < 0.25f);

                for(int w = 0; w < width; w++) {
                    Obstacle obs;
                    obs.z = i * 20.0f;
                    obs.baseLane = (startLane + w) % NUM_LANES;
                    obs.currentLane = static_cast<float>(obs.baseLane);
                    obs.length = 5.0f;
                    obs.isMoving = moving;
                    obs.moveSpeed = 1.5f + pseudoRandom(i + 111) * 2.0f;
                    obs.moveRange = 1.8f;
                    obs.hue = chunkHue; 
                    activeObstacles.push_back(obs);
                }
            } 
            else if (patternType < 0.90f) {
                int numBlocks = 2 + static_cast<int>(pseudoRandom(i + 777) * 2);
                for(int b = 0; b < numBlocks; b++) {
                    int lane = static_cast<int>(pseudoRandom(i + b * 10) * NUM_LANES);
                    Obstacle obs;
                    obs.z = i * 20.0f;
                    obs.baseLane = lane;
                    obs.currentLane = static_cast<float>(lane);
                    obs.length = 5.0f;
                    obs.isMoving = false;
                    obs.hue = pseudoRandom(i + b * 5555); 
                    activeObstacles.push_back(obs);
                }
            } 
            else {
                int maxWallWidth = NUM_LANES / 2;
                int minWallWidth = 4;
                int wallWidth = minWallWidth + static_cast<int>(pseudoRandom(i + 333) * (maxWallWidth - minWallWidth + 1));
                int wallStart = static_cast<int>(pseudoRandom(i + 555) * NUM_LANES);
                
                for(int w = 0; w < wallWidth; w++) {
                    int lane = (wallStart + w) % NUM_LANES;
                    Obstacle obs;
                    obs.z = i * 20.0f;
                    obs.baseLane = lane;
                    obs.currentLane = static_cast<float>(lane);
                    obs.length = 5.0f;
                    obs.isMoving = false;
                    obs.hue = chunkHue; 
                    activeObstacles.push_back(obs);
                }
            }
        }
    }
    lastSpawnedChunk = std::max(lastSpawnedChunk, targetChunk);

    for (auto& obs : activeObstacles) {
        if (obs.isMoving) {
            float offset = std::sin(time * obs.moveSpeed) * obs.moveRange;
            obs.currentLane = static_cast<float>(obs.baseLane) + offset;
            while (obs.currentLane < 0.0f) obs.currentLane += NUM_LANES;
            while (obs.currentLane >= NUM_LANES) obs.currentLane -= NUM_LANES;
        }
    }
    
    activeObstacles.erase(
        std::remove_if(activeObstacles.begin(), activeObstacles.end(),
            [playerAbsoluteZ](const Obstacle& obs) { return obs.z < playerAbsoluteZ - 20.0f; }),
        activeObstacles.end()
    );
}

bool ObstacleManager::checkCollision(float playerAbsoluteZ, int playerLane) const {
    for (const auto& obs : activeObstacles) {
        if (std::abs(playerAbsoluteZ - obs.z) < (obs.length / 2.0f)) {
            float laneDiff = std::abs(static_cast<float>(playerLane) - obs.currentLane);
            if (laneDiff > NUM_LANES / 2.0f) laneDiff = NUM_LANES - laneDiff;
            
            if (laneDiff < 0.7f) return true;
        }
    }
    return false;
}