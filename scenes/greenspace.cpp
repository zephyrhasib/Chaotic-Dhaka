#include "greenspace.h"
#include <GLUT/glut.h>
#include <cmath>


// --- Scene dimensions ---
static int winW = 1520, winH = 920;

// --- Animation state ---
static float cloudShift = 0.10f;
static float leafAngle = 0.5f;
static bool animationActive = false;

// --- Helper functions ---
static void setColor(float r, float g, float b) { glColor3f(r,g,b); }
static void rect(float x1,float y1,float x2,float y2){
    glBegin(GL_QUADS);
    glVertex2f(x1,y1); glVertex2f(x2,y1);
    glVertex2f(x2,y2); glVertex2f(x1,y2);
    glEnd();
}
static void circle(float cx,float cy,float r){
    glBegin(GL_TRIANGLE_FAN);
    for(int i=0;i<=40;i++){
        float a = i*3.14159265f*2/40;
        glVertex2f(cx + cos(a)*r, cy + sin(a)*r);
    }
    glEnd();
}

// --- Objects ---
static void building(float x,float y,float w,float h){
    setColor(0.6,0.6,0.6);
    rect(x,y,x+w,y+h);
    setColor(1,1,1);
    for(float i=y+10;i<y+h-20;i+=28)
        for(float j=x+5;j<x+w-15;j+=18)
            rect(j,i,j+10,i+18);
}

static void tree(float x,float y){
    setColor(0.4,0.2,0); // trunk
    rect(x-3,y,x+3,y+30);

    float sway = sin(leafAngle) * 3.0f;
    float scale = 1.0f + 0.05f*sin(leafAngle*2);

    setColor(0.2,0.7,0.3); // leaves
    circle(x + sway, y+40, 15*scale);
    circle(x-12 + sway, y+28, 12*scale);
    circle(x+12 + sway, y+28, 12*scale);
}

static void cloud(float x,float y,float s){
    setColor(1,1,1);
    circle(x,y,18*s);
    circle(x+18*s,y+8,22*s);
    circle(x-18*s,y+8,22*s);
    circle(x+35*s,y,18*s);
}

// --- Scene drawing ---
void displayGreenspace(){
    glClearColor(0.85,0.88,0.95,1);
    glClear(GL_COLOR_BUFFER_BIT);

    // Background buildings
    for(float x=0;x<winW;x+=95) building(x,100,75,200);

    // Road
    setColor(0.2,0.2,0.2);
    rect(0,300,winW,330);
    setColor(1,1,1);
    for(float x=0;x<winW;x+=120) rect(x+30,312,x+70,318);

    // More buildings
    for(float x=50;x<winW;x+=120) building(x,330,80,230);

    // Divider + trees
    setColor(0.2,0.7,0.3);
    rect(winW/2-35,100,winW/2+35,140);
    tree(winW/2-15,140);
    tree(winW/2+15,140);

    // Side trees
    tree(380,330);
    tree(410,330);

    // Clouds
    cloud(fmod(cloudShift,winW+200)-100, winH-100,1.0);
    cloud(fmod(cloudShift*0.8,winW+300)-150, winH-170,0.9);
    cloud(fmod(cloudShift*1.2,winW+250)-120, winH-220,1.2);
    cloud(fmod(cloudShift*1.1,winW+400)-180, winH-140,0.8);

    glutSwapBuffers();
}

void reshapeGreenspace(int w,int h){
    winW = w; winH = h;
    glViewport(0,0,w,h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0,w,0,h);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// --- Animation timer ---
static void idleFunc(int){
    if(!animationActive) return;
    cloudShift += 1.0f;
    leafAngle += 0.05f;
    glutPostRedisplay();
    glutTimerFunc(16,idleFunc,0);
}


void initGreenspace(){
    cloudShift = 0;
    leafAngle = 0;
}

void startGreenspaceAnimation(){
    animationActive = true;
    idleFunc(0);
}

void stopGreenspaceAnimation(){
    animationActive = false;
}
