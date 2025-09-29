#include "pollution.h"
#include <GLUT/glut.h>

// ---------- Scene functions ----------
void initPollution() {
    // Nothing needed for now, placeholder
}

// ---------- Display ----------
void displayPollution() {
    // 1. Get current window size
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);

    // 2. Clear screen
    glClearColor(0.1f, 0.6f, 0.1f, 1.0f); // green background
    glClear(GL_COLOR_BUFFER_BIT);

    // 3. Reset projection & modelview
    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();


    // 5. Draw text on top of rectangle
    const char* msg = "Pollution & Waste Problem";
    glRasterPos2i(w/2 - 140, h/2); // position relative to window size
    for (const char* c = msg; *c; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
    }

    // 6. Swap buffers
    glutSwapBuffers();
}

// ---------- Reshape ----------
void reshapePollution(int w, int h) {
    // Ensure viewport and projection are updated when window resizes
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}