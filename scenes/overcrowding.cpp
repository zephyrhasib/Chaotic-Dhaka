//
// Created by Hasibul Islam on 9/8/25.
//

#include <GLUT/glut.h>
#include "overcrowding.h"

int overcrowdingWidth = 800, overcrowdingHeight = 600;

void displayOvercrowding() {
    // 🔹 Always clear with a fresh background
    glClearColor(0.9f, 0.5f, 0.1f, 1.0f); // Orange background
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 🔹 Reset matrices each frame
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, overcrowdingWidth, 0, overcrowdingHeight);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    // 🔹 Center text
    const char* msg = "Overcrowded Buildings";
    void* font = GLUT_BITMAP_HELVETICA_18;

    int textWidth = 0;
    for (const char* c = msg; *c; c++) {
        textWidth += glutBitmapWidth(font, *c);
    }

    int x = (overcrowdingWidth - textWidth) / 2;
    int y = overcrowdingHeight / 2;

    glColor3f(1, 1, 1); // White text
    glRasterPos2i(x, y);
    for (const char* c = msg; *c; c++) {
        glutBitmapCharacter(font, *c);
    }

    glutSwapBuffers();
}

void reshapeOvercrowding(int w, int h) {
    overcrowdingWidth = w;
    overcrowdingHeight = h;
    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void initOvercrowding() { /* nothing yet, safe placeholder */ }