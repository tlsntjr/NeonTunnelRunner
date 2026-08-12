#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

class TunnelPlayer {
public:
    int currentLane = 0;       
    float currentAngle = 0.0f; 
    float rollAngle = 0.0f;    
    float absoluteDepth = 0.0f;
    
    float baseSpeed = 25.0f;
    float maxSpeed = 32.0f; 
    float currentSpeed = 25.0f;
    float tunnelRadius = 5.0f;

    float teleportCooldown = 0.0f; 

    void reset();
    void changeLane(int direction);
    void teleportToOpposite();
    void update(float deltaTime);
    glm::vec3 getShipPosition() const;
    glm::mat4 getViewMatrix() const;
};