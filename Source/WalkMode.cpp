#include "../Header/WalkMode.h"
#include "../Header/Util.h"
#include "../Header/TextRenderer.h"
#include <cmath>
#include <iostream>
#include <sstream>
#include <iomanip>

const float MOVE_SPEED = 500.0f; // piksela po sekundi 

void initWalkMode(WalkModeState* state, unsigned int shaderProgram, unsigned int VAO) {
    state->mapOffsetX = 0.0f;
    state->mapOffsetY = 0.0f;
    state->totalDistance = 0.0f;
    state->lastX = 0.0f;
    state->lastY = 0.0f;
    state->shaderProgram = shaderProgram;
    state->VAO = VAO;
    state->mapScale = 70.0f; // mapa je 70x veca od vidljivog dela
    
    // Ucitavanje tekstura 
    state->mapTexture = loadImageToTexture("./Resources/map.png");
    state->pinTexture = loadImageToTexture("./Resources/pin.png");
    state->walkIconTexture = loadImageToTexture("./Resources/walk_icon.png");
    
    // Inicijalizacija text renderer-a
    state->textRenderer = new TextRenderer();
    
    bool fontLoaded = false;
    
    if (state->textRenderer->init("C:/Windows/Fonts/arial.ttf", 48)) {
        fontLoaded = true;
    }
    else if (state->textRenderer->init("C:/Windows/Fonts/calibri.ttf", 48)) {
        fontLoaded = true;
    }
    
    if (!fontLoaded) {
        std::cout << "WARNING: Failed to load any font. Text will not be displayed." << std::endl;
    }
}

void updateWalkMode(WalkModeState* state, GLFWwindow* window, float deltaTime) {
    float moveX = 0.0f;
    float moveY = 0.0f;

    // WASD kontrole
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        moveY -= MOVE_SPEED * deltaTime;
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        moveY += MOVE_SPEED * deltaTime;
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        moveX += MOVE_SPEED * deltaTime;
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        moveX -= MOVE_SPEED * deltaTime;
    }
    
    // Privremena nova pozicija
    float newOffsetX = state->mapOffsetX + moveX;
    float newOffsetY = state->mapOffsetY + moveY;
    
    // Dobijanje dimenzija prozora (da ne bi preslo preko granica slike)
    int screenWidth, screenHeight;
    glfwGetWindowSize(window, &screenWidth, &screenHeight);
    
    // Dimenzije mape
    float mapWidth = screenWidth * state->mapScale;
    float mapHeight = screenHeight * state->mapScale;
    
    // Pozicija mape na ekranu
    float mapX = (screenWidth - mapWidth) / 2.0f + newOffsetX;
    float mapY = (screenHeight - mapHeight) / 2.0f + newOffsetY;
    
    // Mapa ne sme da izlazi van ekrana
    // Leva ivica mape ne sme biti desno od leve ivice ekrana
    if (mapX > 0.0f) {
        newOffsetX = state->mapOffsetX; // Blokiraj kretanje levo
    }
    
    // Desna ivica mape ne sme biti levo od desne ivice ekrana
    if (mapX + mapWidth < screenWidth) {
        newOffsetX = state->mapOffsetX; // Blokiraj kretanje desno
    }
    
    // Donja ivica mape ne sme biti iznad donje ivice ekrana
    if (mapY > 0.0f) {
        newOffsetY = state->mapOffsetY; // Blokiraj kretanje dole
    }
    
    // Gornja ivica mape ne sme biti ispod gornje ivice ekrana
    if (mapY + mapHeight < screenHeight) {
        newOffsetY = state->mapOffsetY; // Blokiraj kretanje gore
    }
    
    // Azuriranje pozicije samo ako je validno
    float actualMoveX = newOffsetX - state->mapOffsetX;
    float actualMoveY = newOffsetY - state->mapOffsetY;
    
    state->mapOffsetX = newOffsetX;
    state->mapOffsetY = newOffsetY;
    
    // Racunanje pređene razdaljine samo za validno kretanje
    float distance = std::sqrt(actualMoveX * actualMoveX + actualMoveY * actualMoveY);
    state->totalDistance += distance;
    
    // Azuriranje poslednje pozicije
    state->lastX += actualMoveX;
    state->lastY += actualMoveY;
}

void renderWalkMode(const WalkModeState* state, int screenWidth, int screenHeight) {
    // Prvo renderuj sve teksture 
    glUseProgram(state->shaderProgram);
    
    // Projekcija za ceo ekran
    float projectionMatrix[16];
    createOrthoMatrix(projectionMatrix, 0.0f, (float)screenWidth, 0.0f, (float)screenHeight);
    glUniformMatrix4fv(glGetUniformLocation(state->shaderProgram, "uProjection"), 1, GL_FALSE, projectionMatrix);
    
	// Renderovanje vidljivog dela mape
    if (state->mapTexture != 0) {
        float modelMatrix[16];
        float mapWidth = screenWidth * state->mapScale;
        float mapHeight = screenHeight * state->mapScale;
        
        // Centriranje mape sa offsetom
        float mapX = (screenWidth - mapWidth) / 2.0f + state->mapOffsetX;
        float mapY = (screenHeight - mapHeight) / 2.0f + state->mapOffsetY;
        
        createModelMatrix(modelMatrix, mapX, mapY, mapWidth, mapHeight);
        glUniformMatrix4fv(glGetUniformLocation(state->shaderProgram, "uModel"), 1, GL_FALSE, modelMatrix);
        glUniform1f(glGetUniformLocation(state->shaderProgram, "uAlpha"), 1.0f);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, state->mapTexture);
        glUniform1i(glGetUniformLocation(state->shaderProgram, "uTex"), 0);
        
        glBindVertexArray(state->VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    }
    
    // Renderovanje pina u centru ekrana
    if (state->pinTexture != 0) {
        float modelMatrix[16];
        float pinWidth = 40.0f;
        float pinHeight = 60.0f;
        float pinX = (screenWidth - pinWidth) / 2.0f;
        float pinY = (screenHeight - pinHeight) / 2.0f;
        
        createModelMatrix(modelMatrix, pinX, pinY, pinWidth, pinHeight);
        glUniformMatrix4fv(glGetUniformLocation(state->shaderProgram, "uModel"), 1, GL_FALSE, modelMatrix);
        glUniform1f(glGetUniformLocation(state->shaderProgram, "uAlpha"), 1.0f);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, state->pinTexture);
        glUniform1i(glGetUniformLocation(state->shaderProgram, "uTex"), 0);
        
        glBindVertexArray(state->VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    }
    
    // Renderovanje ikonice hodanja 
    if (state->walkIconTexture != 0) {
        float modelMatrix[16];
        float iconSize = 50.0f;
        float margin = 10.0f;
        
        createModelMatrix(modelMatrix, margin, screenHeight - iconSize - margin, iconSize, iconSize);
        glUniformMatrix4fv(glGetUniformLocation(state->shaderProgram, "uModel"), 1, GL_FALSE, modelMatrix);
        glUniform1f(glGetUniformLocation(state->shaderProgram, "uAlpha"), 0.8f);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, state->walkIconTexture);
        glUniform1i(glGetUniformLocation(state->shaderProgram, "uTex"), 0);
        
        glBindVertexArray(state->VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    }
    
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    
    // Renderuj tekst 
    if (state->textRenderer != nullptr) {
        // Konvertuj piksele u metre (8000 piksela = 11 kilometara)
        float distanceInMeters = state->totalDistance / 0.17f / state->mapScale;
        
        // Formatiraj tekst sa 2 decimale
        std::ostringstream oss;
        oss << std::fixed << std::setprecision(2) << distanceInMeters << " m";
        std::string distanceText = oss.str();
        
        // Pozicija dole desno sa marginom
        float textX = screenWidth - 250.0f; 
        float textY = 50.0f;
        float textScale = 1.0f;
        
        // Prvo renderuj senku crnu
        state->textRenderer->renderText(distanceText, textX + 2.0f, textY - 2.0f, textScale, 
                                       0.0f, 0.0f, 0.0f, screenWidth, screenHeight);
        
        // Zatim renderuj tekst beli
        state->textRenderer->renderText(distanceText, textX, textY, textScale, 
                                       1.0f, 1.0f, 1.0f, screenWidth, screenHeight);
    }
    
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
    glUseProgram(0);
}

void cleanupWalkMode(WalkModeState* state) {
    if (state->mapTexture != 0) {
        glDeleteTextures(1, &state->mapTexture);
    }
    if (state->pinTexture != 0) {
        glDeleteTextures(1, &state->pinTexture);
    }
    if (state->walkIconTexture != 0) {
        glDeleteTextures(1, &state->walkIconTexture);
    }
    
    // Oslobadjanje text renderer
    if (state->textRenderer != nullptr) {
        delete state->textRenderer;
        state->textRenderer = nullptr;
    }
}
