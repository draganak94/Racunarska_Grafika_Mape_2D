#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <chrono>
#include <thread>
#include <iostream>

#include "../Header/Util.h"
#include "../Header/WalkMode.h"
#include "../Header/MeasureMode.h"

// Enumeracija rezima
enum Mode {
    WALK_MODE,
    MEASURE_MODE
};

// Globalne promenljive za rezim
Mode currentMode = WALK_MODE;
bool rKeyPressed = false;
bool iconClicked = false;

MeasureModeState* g_measureState = nullptr;

void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    // ESC za izlaz
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GLFW_TRUE);
    }
    
    // R taster za prebacivanje režima
    if (key == GLFW_KEY_R && action == GLFW_PRESS && !rKeyPressed) {
        rKeyPressed = true;
        currentMode = (currentMode == WALK_MODE) ? MEASURE_MODE : WALK_MODE;
    }
    if (key == GLFW_KEY_R && action == GLFW_RELEASE) {
        rKeyPressed = false;
    }
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        double xpos, ypos;
        glfwGetCursorPos(window, &xpos, &ypos);
        
        int width, height;
        glfwGetWindowSize(window, &width, &height);
        
        // OpenGL koristi koordinate odozdo, pa moramo konvertovati Y
        float glY = height - ypos;
        
        // Provera da li je kliknuto na ikonicu (gore levo, 50x50 piksela + margina 10)
        float iconSize = 50.0f;
        float margin = 10.0f;
        
        if (xpos >= margin && xpos <= margin + iconSize &&
            glY >= height - iconSize - margin && glY <= height - margin) {
            currentMode = (currentMode == WALK_MODE) ? MEASURE_MODE : WALK_MODE;
        }
        else if (currentMode == MEASURE_MODE && g_measureState != nullptr) {
            handleMeasureModeMouseClick(g_measureState, xpos, ypos, width, height);
        }
    }
}

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    // Kreiranje fullscreen prozora
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = glfwGetVideoMode(monitor);
    
    GLFWwindow* window = glfwCreateWindow(mode->width, mode->height, "Map Viewer", monitor, NULL);
    if (window == NULL) return endProgram("Prozor nije uspeo da se kreira.");
    glfwMakeContextCurrent(window);

    // Postavljanje callback funkcija
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    
    // Ucitaj i postavi kursor kompasa
    GLFWcursor* compassCursor = loadImageToCursor("./Resources/compass.png");
    if (compassCursor != nullptr) {
        glfwSetCursor(window, compassCursor);
    } else {
        std::cout << "UPOZORENJE: Kursor kompasa nije ucitan. Koristi se default kursor." << std::endl;
    }

    if (glewInit() != GLEW_OK) return endProgram("GLEW nije uspeo da se inicijalizuje.");

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Shader program
    unsigned int shaderProgram = createShader("Shaders/basic.vert", "Shaders/basic.frag");
    if (shaderProgram == 0) return endProgram("Shader program nije kreiran uspešno.");

    // VAO/VBO/EBO setup
    float vertices[] = {
        0.0f, 0.0f,   0.0f, 0.0f,
        1.0f, 0.0f,   1.0f, 0.0f,
        1.0f, 1.0f,   1.0f, 1.0f,
        0.0f, 1.0f,   0.0f, 1.0f
    };
    unsigned int indices[] = { 0, 1, 2, 2, 3, 0 };
    unsigned int VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    // Inicijalizacija rezima
    WalkModeState walkState;
    initWalkMode(&walkState, shaderProgram, VAO);
    
    MeasureModeState measureState;
    initMeasureMode(&measureState, shaderProgram, VAO);
    
    g_measureState = &measureState;

    // Ucitaj teksturu sa informacijama o studentu
    unsigned int studentTexture = loadImageToTexture("./Resources/student_info.png");


    // Delta time setup
    auto lastTime = std::chrono::high_resolution_clock::now();
    const double targetFPS = 75.0;
    const double frameTime = 1.0 / targetFPS;

    while (!glfwWindowShouldClose(window))
    {
        auto currentTime = std::chrono::high_resolution_clock::now();
        // std::chrono::duration<float> deltaTimeD = currentTime - lastTime;
        // float deltaTime = deltaTimeD.count();
        
        // Azuriranje i renderovanje u zavisnosti od režima
        if (currentMode == WALK_MODE) {
            glClearColor(0.2f, 0.8f, 0.6f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            
            updateWalkMode(&walkState, window, frameTime);
            renderWalkMode(&walkState, mode->width, mode->height);
        } else {
            updateMeasureMode(&measureState, window, frameTime);
            renderMeasureMode(&measureState, mode->width, mode->height);
        }

        if (studentTexture != 0) {
            glUseProgram(shaderProgram);
            
            float projectionMatrix[16];
            createOrthoMatrix(projectionMatrix, 0.0f, (float)mode->width, 0.0f, (float)mode->height);
            glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "uProjection"), 1, GL_FALSE, projectionMatrix);
            
            float modelMatrix[16];
            float textureWidth = 260.0f;
            float textureHeight = 80.0f;
            float margin = 10.0f;
            createModelMatrix(modelMatrix, margin, margin, textureWidth, textureHeight);
            glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "uModel"), 1, GL_FALSE, modelMatrix);
            
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, studentTexture);
            glUniform1i(glGetUniformLocation(shaderProgram, "uTex"), 0);
            glUniform1f(glGetUniformLocation(shaderProgram, "uAlpha"), 0.8f);
            
            glBindVertexArray(VAO);
            glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
            glBindVertexArray(0);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();

        // Frame limiter
        std::chrono::duration<double> elapsedTime = std::chrono::high_resolution_clock::now() - lastTime;
        auto sleepTime = std::chrono::duration<double>(frameTime) - elapsedTime;
        if (sleepTime.count() > 0.0) {
            std::this_thread::sleep_for(sleepTime);
        }
        lastTime = std::chrono::high_resolution_clock::now();
    }

    cleanupWalkMode(&walkState);
    cleanupMeasureMode(&measureState);
    
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteBuffers(1, &EBO);
    glDeleteProgram(shaderProgram);
    if (studentTexture != 0) glDeleteTextures(1, &studentTexture);
    
    // Oslobodi kursor
    if (compassCursor != nullptr) {
        glfwDestroyCursor(compassCursor);
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}