#include "pollution.h"
#include <GLUT/glut.h>
#include <cmath>
#include <cstdlib>

// --- Animation state ---
static float zoom;
static bool zoomingOut;
static bool animationActive = false;

// --- Colors ---
struct Color { float r, g, b; };
static Color BG      = {0.9f, 0.95f, 1.0f};
static Color ROAD    = {0.2f, 0.2f, 0.2f};
static Color WATER   = {0.2f, 0.4f, 0.8f};
static Color POLLUTE = {0.3f, 0.2f, 0.1f};
static Color BIN     = {0.3f, 0.6f, 0.3f};
static Color GARBAGE = {0.6f, 0.3f, 0.3f};
static Color BUILD   = {0.5f, 0.5f, 0.5f};
static Color WHITE   = {1.0f, 1.0f, 1.0f};

// --- Helper functions ---
static void color(Color c) { glColor3f(c.r, c.g, c.b); }
static void fillRect(float x1, float y1, float x2, float y2) {
    glBegin(GL_QUADS);
    glVertex2f(x1, y1); glVertex2f(x2, y1);
    glVertex2f(x2, y2); glVertex2f(x1, y2);
    glEnd();
}

// --- Drawing ---
static void drawRoad(float W) { color(ROAD); fillRect(0, 100, W, 200); }
static void drawCanal(float W) {
    color(WATER); fillRect(0, 50, W, 100);
    color(POLLUTE);
    for (int i=0; i<8; i++) {
        float cx = 50 + i*150, cy=75;
        glBegin(GL_POLYGON);
        for(int a=0;a<20;a++){
            float ang = 2*M_PI*a/20;
            glVertex2f(cx + cos(ang)*20, cy + sin(ang)*10);
        }
        glEnd();
    }
}
static void drawGarbageBin(float x, float y) {
    color(BIN); fillRect(x, y, x+40, y+60);
    color(GARBAGE);
    for(int i=0;i<5;i++){
        float cx = x+10+i*5, cy = y+60+(i%2)*5;
        glBegin(GL_POLYGON);
        for(int a=0;a<20;a++){
            float ang = 2*M_PI*a/20;
            glVertex2f(cx+cos(ang)*8, cy+sin(ang)*5);
        }
        glEnd();
    }
}
static void drawBuilding(float x, float y, float w, float h){
    color(BUILD); fillRect(x,y,x+w,y+h);
    color(WHITE);
    int rows = h/30, cols = w/20;
    for(int i=0;i<rows;i++)
        for(int j=0;j<cols;j++){
            float wx1=x+j*20+4, wy1=y+i*30+4;
            fillRect(wx1, wy1, wx1+12, wy1+20);
        }
}

// =======================================
// Public functions

void initPollution() {
    // Reset zoom whenever the scene is initialized
    zoom = 1.5f;
    zoomingOut = true;
}

void displayPollution() {
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);

    glClearColor(BG.r, BG.g, BG.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glPushMatrix();
    glScalef(zoom, zoom, 1.0f);
    glTranslatef(-(w/2)*(zoom-1)/zoom, -(h/2)*(zoom-1)/zoom, 0);

    drawRoad((float)w);
    drawCanal((float)w);
    drawGarbageBin(150,200);
    drawGarbageBin(400,200);
    for(float x=0;x<w;x+=150) drawBuilding(x,260,100,250+(int)x%120);

    glPopMatrix();
    glutSwapBuffers();
}

void reshapePollution(int w, int h) {
    glViewport(0,0,w,h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0,w,0,h);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// --- Timer function ---
static void timerFunc(int) {
    if(!animationActive) return; // stop if inactive
    if(zoomingOut){ zoom -= 0.01f; if(zoom <=1.0f) zoomingOut=false; }
    glutPostRedisplay();
    glutTimerFunc(30, timerFunc, 0);
}

void startPollutionAnimation() {
    // Reset zoom each time animation starts
    zoom = 1.5f;
    zoomingOut = true;

    if(!animationActive){
        animationActive = true;
        timerFunc(0);
    }
}

void stopPollutionAnimation() {
    animationActive = false;
}
