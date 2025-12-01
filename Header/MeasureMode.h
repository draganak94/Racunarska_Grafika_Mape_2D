#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <vector>

class TextRenderer;

// Struktura za cuvanje tacke
struct Point {
    float x;
    float y;
};

// Stanje rezima merenja
struct MeasureModeState {
    unsigned int measureIconTexture;
    unsigned int mapTexture;
    unsigned int whiteTexture;  // Tekstura za belu boju
    unsigned int shaderProgram;
    unsigned int VAO;
    
    // Tacke i linije
    std::vector<Point> points;
    float totalDistance;
    
    // Text renderer za prikaz razdaljine
    TextRenderer* textRenderer;
    
    // Mouse state
    bool leftMousePressed;
    double lastMouseX;
    double lastMouseY;
};

void initMeasureMode(MeasureModeState* state, unsigned int shaderProgram, unsigned int VAO);

void updateMeasureMode(MeasureModeState* state, GLFWwindow* window, float deltaTime);

void renderMeasureMode(const MeasureModeState* state, int screenWidth, int screenHeight);

void cleanupMeasureMode(MeasureModeState* state);

void handleMeasureModeMouseClick(MeasureModeState* state, double mouseX, double mouseY, int screenWidth, int screenHeight);
