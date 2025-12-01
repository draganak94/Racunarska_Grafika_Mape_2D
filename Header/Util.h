#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <string>

int endProgram(std::string message);
unsigned int createShader(const char* vsSource, const char* fsSource);
unsigned loadImageToTexture(const char* filePath);
GLFWcursor* loadImageToCursor(const char* filePath);

// Funkcija za kreiranje ortogonalne projekcije
void createOrthoMatrix(float* matrix, float left, float right, float bottom, float top);

// Funkcija za kreiranje modela matrice za pozicioniranje teksture
void createModelMatrix(float* matrix, float x, float y, float width, float height);