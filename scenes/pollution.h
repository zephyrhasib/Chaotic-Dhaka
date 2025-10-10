#ifndef POLLUTION_H
#define POLLUTION_H

void initPollution();
void displayPollution();
void reshapePollution(int w, int h);

// Animation control
void startPollutionAnimation(); // starts zoom timer
void stopPollutionAnimation();  // stops zoom timer

#endif // POLLUTION_H
