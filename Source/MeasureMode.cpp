#include "../Header/MeasureMode.h"
#include "../Header/Util.h"
#include "../Header/TextRenderer.h"
#include <iostream>
#include <cmath>
#include <sstream>
#include <iomanip>

const float POINT_RADIUS = 8.0f; //Radijus klika tacke
const float POINT_CLICK_THRESHOLD = 15.0f; 

// Pomocna funkcija za racunanje razdaljine izmedju dve tacke
float calculateDistance(const Point& p1, const Point& p2) {
    float dx = p2.x - p1.x;
    float dy = p2.y - p1.y;
    return std::sqrt(dx * dx + dy * dy);
}

// Funkcija za proveru da li je klik bio na nekoj tacki
int findPointAtPosition(const MeasureModeState* state, float x, float y) {
    for (size_t i = 0; i < state->points.size(); i++) {
        float dist = calculateDistance(state->points[i], Point{x, y});
        if (dist <= POINT_CLICK_THRESHOLD) {
            return (int)i;
        }
    }
    return -1; // Nije pronadjena tacka
}

// Funkcija za racunanje ukupne razdaljine
float calculateTotalDistance(const std::vector<Point>& points) {
    if (points.size() < 2) return 0.0f;
    
    float total = 0.0f;
    for (size_t i = 0; i < points.size() - 1; i++) {
        total += calculateDistance(points[i], points[i + 1]);
    }
    return total;
}

void initMeasureMode(MeasureModeState* state, unsigned int shaderProgram, unsigned int VAO) {
    state->shaderProgram = shaderProgram;
    state->VAO = VAO;
    state->totalDistance = 0.0f;
    state->leftMousePressed = false;
    state->lastMouseX = 0.0;
    state->lastMouseY = 0.0;
    
    // Ucitavanje ikonice merenja
    state->measureIconTexture = loadImageToTexture("./Resources/measure_icon.png");
    if (state->measureIconTexture == 0) {
        std::cout << "UPOZORENJE: Ikonica merenja nije ucitana. Dodajte 'measure_icon.png' u Resources/" << std::endl;
    }
    
    // Ucitavanje mape
    state->mapTexture = loadImageToTexture("./Resources/map.png");
    
    unsigned char whitePixel[4] = { 255, 255, 255, 255 };
    glGenTextures(1, &state->whiteTexture);
    glBindTexture(GL_TEXTURE_2D, state->whiteTexture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, whitePixel);
    glBindTexture(GL_TEXTURE_2D, 0);
    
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

void updateMeasureMode(MeasureModeState* state, GLFWwindow* window, float deltaTime) {
}

void handleMeasureModeMouseClick(MeasureModeState* state, double mouseX, double mouseY, int screenWidth, int screenHeight) {
    // Konvertovanje Y koordinate 
    float glY = screenHeight - mouseY;
    float glX = mouseX;
    
    // Provera da li je kliknuto na postojecu tacku
    int clickedPointIndex = findPointAtPosition(state, glX, glY);
    
    if (clickedPointIndex != -1) {
        // Kliknuto je na postojecu tacku = brisemo je
        std::vector<Point> newPoints;
        
        // Kopiramo sve tacke osim kliknute
        for (size_t i = 0; i < state->points.size(); i++) {
            if (i != clickedPointIndex) {
                newPoints.push_back(state->points[i]);
            }
        }
        
        state->points = newPoints;
        
        // Azuriramo ukupnu razdaljinu
        state->totalDistance = calculateTotalDistance(state->points);
    } else {
        // Dodajemo novu tacku
        Point newPoint;
        newPoint.x = glX;
        newPoint.y = glY;
        
        state->points.push_back(newPoint);
        
        // Azuriramo ukupnu razdaljinu
        state->totalDistance = calculateTotalDistance(state->points);
    }
}

void renderCircle(unsigned int VAO, unsigned int shaderProgram, unsigned int whiteTexture,
                  float centerX, float centerY, float radius, int screenWidth, int screenHeight) {
    // Bind white texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    glUniform1i(glGetUniformLocation(shaderProgram, "uTex"), 0);
    
    float modelMatrix[16];
    createModelMatrix(modelMatrix, centerX - radius, centerY - radius, radius * 2, radius * 2);
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "uModel"), 1, GL_FALSE, modelMatrix);
    glUniform1f(glGetUniformLocation(shaderProgram, "uAlpha"), 1.0f);
    
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

// Pomocna funkcija za renderovanje linije
void renderLine(unsigned int VAO, unsigned int shaderProgram, unsigned int whiteTexture,
                float x1, float y1, float x2, float y2, int screenWidth, int screenHeight) {
    // Bind white texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, whiteTexture);
    glUniform1i(glGetUniformLocation(shaderProgram, "uTex"), 0);
    
    // Racunanje duzine i ugla linije
    float dx = x2 - x1;
    float dy = y2 - y1;
    float length = std::sqrt(dx * dx + dy * dy);
	float angle = std::atan2(dy, dx); // Ugao izmedju x ose i vektora linije
    
    float lineWidth = 3.0f;
    
    // Kreiramo rotiranu matricu za liniju
    float cosA = std::cos(angle);
    float sinA = std::sin(angle);
    
    float modelMatrix[16] = {
        length * cosA, length * sinA, 0, 0,
        -lineWidth * sinA, lineWidth * cosA, 0, 0,
        0, 0, 1, 0,
        x1, y1, 0, 1
    };
    
    glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "uModel"), 1, GL_FALSE, modelMatrix);
    glUniform1f(glGetUniformLocation(shaderProgram, "uAlpha"), 1.0f);
    
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
}

void renderMeasureMode(const MeasureModeState* state, int screenWidth, int screenHeight) {
    // Zeleni ekran
    glClearColor(0.0f, 0.8f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    
    glUseProgram(state->shaderProgram);
    
    // Projekcija za ceo ekran
    float projectionMatrix[16];
    createOrthoMatrix(projectionMatrix, 0.0f, (float)screenWidth, 0.0f, (float)screenHeight);
    glUniformMatrix4fv(glGetUniformLocation(state->shaderProgram, "uProjection"), 1, GL_FALSE, projectionMatrix);
    
    // Renderovanje mape preko celog ekrana
    if (state->mapTexture != 0) {
        float modelMatrix[16];
        createModelMatrix(modelMatrix, 0.0f, 0.0f, (float)screenWidth, (float)screenHeight);
        glUniformMatrix4fv(glGetUniformLocation(state->shaderProgram, "uModel"), 1, GL_FALSE, modelMatrix);
        glUniform1f(glGetUniformLocation(state->shaderProgram, "uAlpha"), 1.0f);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, state->mapTexture);
        glUniform1i(glGetUniformLocation(state->shaderProgram, "uTex"), 0);
        
        glBindVertexArray(state->VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }
    
    // Renderovanje linija izmedju tacaka
    if (state->points.size() >= 2) {
        for (size_t i = 0; i < state->points.size() - 1; i++) {
            renderLine(state->VAO, state->shaderProgram, state->whiteTexture,
                      state->points[i].x, state->points[i].y,
                      state->points[i + 1].x, state->points[i + 1].y,
                      screenWidth, screenHeight);
        }
    }
    
    // Renderovanje tacaka 
    for (size_t i = 0; i < state->points.size(); i++) {
        renderCircle(state->VAO, state->shaderProgram, state->whiteTexture,
                    state->points[i].x, state->points[i].y, 
                    POINT_RADIUS, screenWidth, screenHeight);
    }
    
    // Renderovanje ikonice merenja 
    if (state->measureIconTexture != 0) {
        float modelMatrix[16];
        float iconSize = 50.0f;
        float margin = 10.0f;
        
        createModelMatrix(modelMatrix, margin, screenHeight - iconSize - margin, iconSize, iconSize);
        glUniformMatrix4fv(glGetUniformLocation(state->shaderProgram, "uModel"), 1, GL_FALSE, modelMatrix);
        glUniform1f(glGetUniformLocation(state->shaderProgram, "uAlpha"), 0.8f);
        
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, state->measureIconTexture);
        glUniform1i(glGetUniformLocation(state->shaderProgram, "uTex"), 0);
        
        glBindVertexArray(state->VAO);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }
    
    glBindTexture(GL_TEXTURE_2D, 0);
    
    // Renderovanje teksta sa ukupnom razdaljinom
    if (state->textRenderer != nullptr && state->points.size() >= 2) {
        // Konvertuj piksele u metre (8000 piksela = 11 kilometara)
        float distanceInMeters = state->totalDistance / 0.17f;
        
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
    glUseProgram(0);
}

void cleanupMeasureMode(MeasureModeState* state) {
    if (state->measureIconTexture != 0) {
        glDeleteTextures(1, &state->measureIconTexture);
    }
    if (state->mapTexture != 0) {
        glDeleteTextures(1, &state->mapTexture);
    }
    if (state->whiteTexture != 0) {
        glDeleteTextures(1, &state->whiteTexture);
    }
    
    if (state->textRenderer != nullptr) {
        delete state->textRenderer;
        state->textRenderer = nullptr;
    }
    
    state->points.clear();
}
