#include <GLUT/glut.h>
#include "greenspace.h"

int greenspaceWidth = 800, greenspaceHeight = 600;

void initGreenspace() { /* placeholder */ }

void displayGreenspace() {
    glClearColor(0.2, 0.4, 0.9, 1.0); // BLUE background
    glClear(GL_COLOR_BUFFER_BIT);

    glColor3f(1, 1, 1);
    glRasterPos2i(greenspaceWidth/2 - 120, greenspaceHeight/2);
    const char* msg = "Lack of Green Space & Parks";
    for (const char* c = msg; *c; c++) 
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);

    glutSwapBuffers();
}

void reshapeGreenspace(int w, int h) {
    greenspaceWidth = w;
    greenspaceHeight = h;
    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}
