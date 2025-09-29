//
// Created by Hasibul Islam on 9/8/25.
//

#include <GLUT/glut.h>
#include <OpenGL/gl.h>
#include <iostream>
#include "../libs/stb_image.h"
#include "outro.h"

GLuint outroTexID;
int outro_Width = 800, outro_Height = 600;

// ---------- Texture Loader ----------
GLuint loadOutroTexture(const char* filename) {
    stbi_set_flip_vertically_on_load(true);

    int width, height, nrChannels;
    unsigned char* data = stbi_load(filename, &width, &height, &nrChannels, 0);
    if (!data) {
        std::cerr << "Failed to load image: " << filename << std::endl;
        exit(1);
    }

    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    GLenum format = (nrChannels == 4) ? GL_RGBA : GL_RGB;
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0,
                 format, GL_UNSIGNED_BYTE, data);

    stbi_image_free(data);
    return id;
}

// ---------- Text Drawing ----------
void drawOutroText(const char* msg, float x, float y, float size) {
    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(size, size, 1);
    for (const char* c = msg; *c; c++) {
        glutStrokeCharacter(GLUT_STROKE_ROMAN, *c);
    }
    glPopMatrix();
}

// ---------- Scene Functions ----------
void displayOutro() {
    // 🔹 Always clear screen with a base color
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 🔹 Reset matrices to avoid state leakage
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, outro_Width, 0, outro_Height);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // ---------- Draw background image ----------
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, outroTexID);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glColor4f(1.0, 1.0, 1.0, 0.5f);  // 50% transparent
    glBegin(GL_QUADS);
        glTexCoord2f(0, 0); glVertex2f(0, 0);
        glTexCoord2f(1, 0); glVertex2f(outro_Width, 0);
        glTexCoord2f(1, 1); glVertex2f(outro_Width, outro_Height);
        glTexCoord2f(0, 1); glVertex2f(0, outro_Height);
    glEnd();

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);

    // ---------- Draw Outro Message ----------
    glColor3f(1.0, 1.0, 0.0);
    drawOutroText("Thank you for exploring Dhaka's challenges",
                  outro_Width * 0.1f, outro_Height / 2.0f, 0.25f);

    glColor3f(1.0, 1.0, 1.0);
    drawOutroText("Together, we can build a better future!",
                  outro_Width * 0.1f, outro_Height / 2.0f - 100, 0.15f);

    glutSwapBuffers();
}

void reshapeOutro(int w, int h) {
    outro_Width = w;
    outro_Height = h;

    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void initOutro() {
    outroTexID = loadOutroTexture("../assets/images/outro_bg.png");
}