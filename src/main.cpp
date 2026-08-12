#ifdef _WIN32
#include <windows.h>
#endif

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <vector>
#include <cmath>
#include <string>
#include <ctime>

#include "Shader.h"
#include "Mesh.h"
#include "Player.h"
#include "ObstacleManager.h"
#include "Audio.h"

int main() {
    srand(static_cast<unsigned int>(time(NULL)));

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif

    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1024, 768, "Neon Tunnel Runner - Refactored", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glEnable(GL_DEPTH_TEST);

    AudioManager::getInstance().init();
    AudioManager::getInstance().startBGM();
    
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    TunnelPlayer player;
    player.reset();

    std::vector<Vertex> tunnelVertices; std::vector<unsigned int> tunnelIndices;
    generateTunnelMesh(player.tunnelRadius, 500.0f, NUM_LANES, 250, tunnelVertices, tunnelIndices);
    GLuint tunnelVBO, tunnelEBO;
    GLuint tunnelVAO = createMeshBuffer(tunnelVertices, tunnelIndices, tunnelVBO, tunnelEBO);

    std::vector<Vertex> obsVertices; std::vector<unsigned int> obsIndices;
    generateCellObstacle(player.tunnelRadius, 0.6f, 5.0f, obsVertices, obsIndices);
    GLuint obsVBO, obsEBO;
    GLuint obsVAO = createMeshBuffer(obsVertices, obsIndices, obsVBO, obsEBO);

    std::vector<Vertex> bikerVertices; std::vector<unsigned int> bikerIndices;
    generateBikerMesh(bikerVertices, bikerIndices);
    GLuint bikerVBO, bikerEBO;
    GLuint bikerVAO = createMeshBuffer(bikerVertices, bikerIndices, bikerVBO, bikerEBO);

    ObstacleManager obsManager;
    float lastFrame = 0.0f;
    float titleTimer = 0.0f; 
    int highScore = 0;       
    bool isGameOver = false; 
    bool showUI = false;
    float gameOverTimer = 0.0f; // 충돌 소리가 끝날 때까지 팝업을 유예하는 타이머

    bool lastLeftState = false;
    bool lastRightState = false;
    bool lastSpaceState = false; 

    GLint loc_Model = glGetUniformLocation(shaderProgram, "model");
    GLint loc_View = glGetUniformLocation(shaderProgram, "view");
    GLint loc_Proj = glGetUniformLocation(shaderProgram, "projection");
    GLint loc_Time = glGetUniformLocation(shaderProgram, "uTime");
    GLint loc_Speed = glGetUniformLocation(shaderProgram, "uSpeed");
    GLint loc_Resolution = glGetUniformLocation(shaderProgram, "uResolution");
    GLint loc_Curve = glGetUniformLocation(shaderProgram, "uCurve");
    GLint loc_CamPos = glGetUniformLocation(shaderProgram, "uCameraPos");
    GLint loc_ObjectType = glGetUniformLocation(shaderProgram, "uObjectType");
    GLint loc_ObstacleHue = glGetUniformLocation(shaderProgram, "uObstacleHue");

    float laneAngleSpan = (2.0f * 3.14159265359f) / NUM_LANES;

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        if (!isGameOver) {
            bool currentLeft = (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS);
            bool currentRight = (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS || glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS);
            bool currentSpace = (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS);

            if (currentLeft && !lastLeftState)   player.changeLane(1);  
            if (currentRight && !lastRightState) player.changeLane(-1); 
            
            if (currentSpace && !lastSpaceState) {
                player.teleportToOpposite();
                AudioManager::getInstance().playDashSFX();
            }

            lastLeftState = currentLeft;
            lastRightState = currentRight;
            lastSpaceState = currentSpace;

            player.update(deltaTime);
            obsManager.update(player.absoluteDepth, currentFrame);

            if (static_cast<int>(player.absoluteDepth) > highScore) {
                highScore = static_cast<int>(player.absoluteDepth);
            }

            if (obsManager.checkCollision(player.absoluteDepth, player.currentLane)) {
                isGameOver = true;
                showUI = true;
                gameOverTimer = 0.35f; // 소리가 끝나는 시간을 보장
                AudioManager::getInstance().playCrashSFX();
            }
        }

        titleTimer += deltaTime;
        if (titleTimer > 0.05f) {
            titleTimer = 0.0f;
            char titleBuffer[256];
            snprintf(titleBuffer, sizeof(titleBuffer),
                "Neon Tunnel Runner | Distance: %dm | Speed: %dm/s | Best: %dm | Space: Dash",
                static_cast<int>(player.absoluteDepth), static_cast<int>(player.currentSpeed), highScore);
            glfwSetWindowTitle(window, titleBuffer);
        }

        glClearColor(0.005f, 0.005f, 0.02f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        float dynamicFOV = 75.0f + (player.currentSpeed - player.baseSpeed) * 0.25f;
        
        glm::mat4 view = player.getViewMatrix();
        glm::mat4 projection = glm::perspective(glm::radians(dynamicFOV), 1024.0f / 768.0f, 0.1f, 300.0f);
        
        glUniformMatrix4fv(loc_View, 1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(loc_Proj, 1, GL_FALSE, glm::value_ptr(projection));
        glUniform1f(loc_Time, currentFrame);
        glUniform1f(loc_Speed, player.currentSpeed);
        glUniform2f(loc_Resolution, 1024.0f, 768.0f);
        glUniform3fv(loc_CamPos, 1, glm::value_ptr(player.getShipPosition()));

        float curveX = std::sin(currentFrame * 0.35f) * 2.5f + std::sin(currentFrame * 0.15f) * 1.5f;
        float curveY = std::cos(currentFrame * 0.25f) * 1.8f + std::cos(currentFrame * 0.1f) * 1.0f;
        glUniform2f(loc_Curve, curveX, curveY);

        // --- A. 터널 렌더링 ---
        glUniform1i(loc_ObjectType, 0);
        float tunnelZOffset = std::floor(player.absoluteDepth / 100.0f) * 100.0f - 100.0f;
        glm::mat4 tunnelModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, tunnelZOffset));
        glUniformMatrix4fv(loc_Model, 1, GL_FALSE, glm::value_ptr(tunnelModel));

        glBindVertexArray(tunnelVAO);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(tunnelIndices.size()), GL_UNSIGNED_INT, 0);

        // --- B. 장애물 렌더링 ---
        glBindVertexArray(obsVAO);

        for (const auto& obs : obsManager.activeObstacles) {
            glm::mat4 obsModel = glm::mat4(1.0f);
            obsModel = glm::translate(obsModel, glm::vec3(0.0f, 0.0f, obs.z));
            obsModel = glm::rotate(obsModel, obs.currentLane * laneAngleSpan, glm::vec3(0.0f, 0.0f, 1.0f));

            glUniformMatrix4fv(loc_Model, 1, GL_FALSE, glm::value_ptr(obsModel));
            glUniform1f(loc_ObstacleHue, obs.hue);
            
            glUniform1i(loc_ObjectType, 1);
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(obsIndices.size()), GL_UNSIGNED_INT, 0);

            glUniform1i(loc_ObjectType, 2);
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            glLineWidth(1.0f);
            glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(obsIndices.size()), GL_UNSIGNED_INT, 0);

            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        // --- C. 3D 네온 바이커 2-Pass 렌더링 ---
        glBindVertexArray(bikerVAO);

        glm::mat4 bikerModel = glm::mat4(1.0f);
        glm::vec3 baseShipPos = glm::vec3((player.tunnelRadius - 0.4f) * std::cos(player.currentAngle), (player.tunnelRadius - 0.4f) * std::sin(player.currentAngle), player.absoluteDepth);
        bikerModel = glm::translate(bikerModel, baseShipPos);
        bikerModel = glm::rotate(bikerModel, player.currentAngle + player.rollAngle, glm::vec3(0.0f, 0.0f, 1.0f));
        bikerModel = glm::scale(bikerModel, glm::vec3(0.55f));

        glUniformMatrix4fv(loc_Model, 1, GL_FALSE, glm::value_ptr(bikerModel));

        glUniform1i(loc_ObjectType, 3);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(bikerIndices.size()), GL_UNSIGNED_INT, 0);

        glUniform1i(loc_ObjectType, 4);
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        glLineWidth(1.0f);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(bikerIndices.size()), GL_UNSIGNED_INT, 0);

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        glfwSwapBuffers(window);
        glfwPollEvents();

        if (isGameOver && showUI) {
            gameOverTimer -= deltaTime;
            if (gameOverTimer <= 0.0f) {
                showUI = false;
                char msgBoxText[256];
                snprintf(msgBoxText, sizeof(msgBoxText), 
                    "Game Over !\n\nScore: %dm\n\n다시 시작하시겠습니까?", 
                    static_cast<int>(player.absoluteDepth));
                
#ifdef _WIN32
                int response = MessageBoxA(NULL, msgBoxText, "Result", MB_YESNO | MB_ICONQUESTION);
                if (response == IDYES) {
                    player.reset();
                    obsManager.reset();
                    isGameOver = false;
                    lastSpaceState = true; 
                } else {
                    glfwSetWindowShouldClose(window, true);
                }
#else
                std::cout << msgBoxText << " (y/n): ";
                char c; std::cin >> c;
                if (c == 'y' || c == 'Y') {
                    player.reset();
                    obsManager.reset();
                    isGameOver = false;
                } else {
                    glfwSetWindowShouldClose(window, true);
                }
#endif
            }
        }
    }

    glDeleteVertexArrays(1, &tunnelVAO); glDeleteBuffers(1, &tunnelVBO); glDeleteBuffers(1, &tunnelEBO);
    glDeleteVertexArrays(1, &obsVAO);    glDeleteBuffers(1, &obsVBO);    glDeleteBuffers(1, &obsEBO);
    glDeleteVertexArrays(1, &bikerVAO);  glDeleteBuffers(1, &bikerVBO);  glDeleteBuffers(1, &bikerEBO);
    glDeleteProgram(shaderProgram);

    AudioManager::getInstance().cleanup();

    glfwTerminate();
    return 0;
}