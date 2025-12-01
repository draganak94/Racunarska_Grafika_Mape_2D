#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>

class TextRenderer;

struct WalkModeState {
    float mapOffsetX;
    float mapOffsetY;
    float totalDistance;
    float lastX;
    float lastY;
    unsigned int mapTexture;
    unsigned int pinTexture;
    unsigned int walkIconTexture;
    unsigned int shaderProgram;
    unsigned int VAO;
    float mapScale;  // skala mape
    TextRenderer* textRenderer;  // Pointer na text renderer
};

void initWalkMode(WalkModeState* state, unsigned int shaderProgram, unsigned int VAO);
void updateWalkMode(WalkModeState* state, GLFWwindow* window, float deltaTime);
void renderWalkMode(const WalkModeState* state, int screenWidth, int screenHeight);
void cleanupWalkMode(WalkModeState* state);
