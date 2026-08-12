#include "Player.h"
#include "Mesh.h"
#include <cmath>
#include <algorithm>

void TunnelPlayer::reset() {
    currentLane = 0;
    float laneAngleSpan = (2.0f * 3.14159265359f) / NUM_LANES;
    currentAngle = (currentLane + 0.5f) * laneAngleSpan;
    rollAngle = 0.0f;
    absoluteDepth = 0.0f;
    currentSpeed = baseSpeed;
    teleportCooldown = 0.0f;
}

void TunnelPlayer::changeLane(int direction) {
    currentLane = (currentLane + direction + NUM_LANES) % NUM_LANES;
}

void TunnelPlayer::teleportToOpposite() {
    if (teleportCooldown > 0.0f) return;
    currentLane = (currentLane + NUM_LANES / 2) % NUM_LANES;
    teleportCooldown = 0.5f;
}

void TunnelPlayer::update(float deltaTime) {
    if (teleportCooldown > 0.0f) {
        teleportCooldown -= deltaTime;
    }

    currentSpeed = std::min(maxSpeed, baseSpeed + std::sqrt(absoluteDepth) * 0.3f);
    absoluteDepth += currentSpeed * deltaTime;

    float laneAngleSpan = (2.0f * 3.14159265359f) / NUM_LANES;
    float targetAngle = (currentLane + 0.5f) * laneAngleSpan;

    float diff = targetAngle - currentAngle;
    const float PI = 3.14159265359f;
    const float TWO_PI = 6.28318530718f;
    
    while (diff > PI)  diff -= TWO_PI;
    while (diff < -PI) diff += TWO_PI;

    currentAngle += diff * std::min(1.0f, 20.0f * deltaTime);

    if (currentAngle > TWO_PI) currentAngle -= TWO_PI;
    if (currentAngle < 0.0f)   currentAngle += TWO_PI;

    float targetRoll = diff * 3.2f;
    targetRoll = std::max(-0.65f, std::min(0.65f, targetRoll));
    rollAngle += (targetRoll - rollAngle) * std::min(1.0f, 18.0f * deltaTime);
}

glm::vec3 TunnelPlayer::getShipPosition() const {
    float r = tunnelRadius - 0.4f; 
    return glm::vec3(r * std::cos(currentAngle), r * std::sin(currentAngle), absoluteDepth);
}

glm::mat4 TunnelPlayer::getViewMatrix() const {
    float cosA = std::cos(currentAngle);
    float sinA = std::sin(currentAngle);

    float speedRatio = (currentSpeed - baseSpeed) / (maxSpeed - baseSpeed);
    float camDistOffset = speedRatio * 1.2f;

    float camRadius = 3.5f; 
    glm::vec3 camPos(camRadius * cosA, camRadius * sinA, absoluteDepth - (3.5f + camDistOffset));

    float targetRadius = 4.6f;
    glm::vec3 target(targetRadius * cosA, targetRadius * sinA, absoluteDepth + 15.0f);

    glm::vec3 up(-cosA, -sinA, 0.0f); 

    return glm::lookAt(camPos, target, up);
}