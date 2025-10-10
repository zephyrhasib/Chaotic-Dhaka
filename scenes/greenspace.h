#ifndef GREENSPACE_H
#define GREENSPACE_H

void initGreenspace();
void displayGreenspace();
void reshapeGreenspace(int w, int h);

// Animation control
void startGreenspaceAnimation(); // start cloud & leaf motion
void stopGreenspaceAnimation();  // stop animation

#endif // GREENSPACE_H
