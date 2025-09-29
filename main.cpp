#include <GLUT/glut.h>
#include "scenes/intro.h"
#include "scenes/traffic.h"
#include "scenes/pollution.h"
#include "scenes/greenspace.h"
#include "scenes/overcrowding.h"
#include "scenes/outro.h"

// Scene IDs
enum Scene {
    SCENE_INTRO = 0,
    SCENE_TRAFFIC,
    SCENE_POLLUTION,
    SCENE_GREENSPACE,
    SCENE_OVERCROWDING,
    SCENE_OUTRO,
    SCENE_COUNT
};

int currentScene = SCENE_INTRO;

// Dispatcher for Display
void displayDispatcher() {
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);

    switch (currentScene) {
        case SCENE_INTRO:
            reshapeIntro(w, h);
            displayIntro();
            break;
        case SCENE_TRAFFIC:
            reshapeTraffic(w, h);
            displayTraffic();
            break;
        case SCENE_POLLUTION:
            reshapePollution(w, h);
            displayPollution();
            break;
        case SCENE_GREENSPACE:
            reshapeGreenspace(w, h);
            displayGreenspace();
            break;
        case SCENE_OVERCROWDING:
            reshapeOvercrowding(w, h);
            displayOvercrowding();
            break;
        case SCENE_OUTRO:
            reshapeOutro(w, h);
            displayOutro();
            break;
    }
}

// Dispatcher for Reshape
void reshapeDispatcher(int w, int h) {
    switch (currentScene) {
        case SCENE_INTRO: reshapeIntro(w, h); break;
        case SCENE_TRAFFIC: reshapeTraffic(w, h); break;
        case SCENE_POLLUTION: reshapePollution(w, h); break;
        case SCENE_GREENSPACE: reshapeGreenspace(w, h); break;
        case SCENE_OVERCROWDING: reshapeOvercrowding(w, h); break;
        case SCENE_OUTRO: reshapeOutro(w, h); break;
    }
}

// Handle Left/Right arrow keys
void specialKeys(int key, int x, int y) {
    int prevScene = currentScene;

    if (key == GLUT_KEY_RIGHT) {
        currentScene = (currentScene + 1) % SCENE_COUNT;
    } else if (key == GLUT_KEY_LEFT) {
        currentScene = (currentScene - 1 + SCENE_COUNT) % SCENE_COUNT;
    }

    // --- Audio handling for Traffic scene ---
    if (prevScene == SCENE_TRAFFIC && currentScene != SCENE_TRAFFIC) {
        stopTrafficAudio();  // leaving traffic
    }
    if (currentScene == SCENE_TRAFFIC && prevScene != SCENE_TRAFFIC) {
        startTrafficAudio(); // entering traffic
    }

    glutPostRedisplay(); // redraw after scene change
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);

    int screenW = glutGet(GLUT_SCREEN_WIDTH);
    int screenH = glutGet(GLUT_SCREEN_HEIGHT);
    glutInitWindowSize(screenW, screenH);
    glutInitWindowPosition(0, 0);
    glutCreateWindow("Chaotic Dhaka City");

    // Initialize all scenes
    initIntro();
    initTraffic();
    initPollution();
    initGreenspace();
    initOvercrowding();
    initOutro();

    // GLUT callbacks
    glutDisplayFunc(displayDispatcher);
    glutReshapeFunc(reshapeDispatcher);
    glutSpecialFunc(specialKeys); // Arrow keys navigation

    glutMainLoop();
    return 0;
}







