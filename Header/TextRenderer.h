#pragma once
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <map>
#include <string>

// Struktura za cuvanje informacija o karakteru
struct Character {
    unsigned int textureID;  // ID texture 
    int sizeX;              
    int sizeY;              
    int bearingX;           
    int bearingY;           
    unsigned int advance;   // Horizontalni offset do sledeceg 
};

// Klasa za renderovanje teksta
class TextRenderer {
public:
    TextRenderer();
    ~TextRenderer();
    
    bool init(const char* fontPath, unsigned int fontSize);
    void renderText(const std::string& text, float x, float y, float scale, 
                   float r, float g, float b, float screenWidth, float screenHeight);
    void cleanup();
    
private:
    FT_Library ft;
    FT_Face face;
    std::map<char, Character> characters;
    unsigned int VAO, VBO;
    unsigned int shaderProgram;
    
    unsigned int createTextShader();
};
