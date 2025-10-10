// overcrowding.cpp
#include "overcrowding.h"
#include <GLUT/glut.h>
#include <cmath>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <random>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// ----------------------
// All scene-local symbols
// ----------------------
static bool animationActive = false;
static bool earthquakeActive = false;
static bool earthquakeToggle = false;
static bool dayNightToggle = true;

static float blinkTimer = 0.0f;
static float cloudTimer = 0.0f;
static float birdTimer = 0.0f;
static float starTimer = 0.0f;
static float quakePhase = 0.0f;

// ----------------------
// Structs (exactly from original)
// ----------------------
struct Building {
    float x, width, height;
    float r, g, b;
    bool onFire;
    bool hasAntenna;
    int windowPattern;
    bool isDamaged;
    bool overcrowded;
    int illegalFloors;
    bool blinking;
    std::vector<bool> windowsLit;
};

struct Alley {
    float x, width;
    bool blocked;
    bool hasGarbage;
    bool isNarrow;
};

struct Particle {
    float x, y;
    float vx, vy;
    float life;
    float size;
    float r, g, b;
};

struct ConstructionSite {
    float x, width;
    int constructionProgress;
    bool hasCrane;
};

struct CableLine {
    float startX, startY;
    float endX, endY;
    bool hasPole;
    float poleHeight;
    int cableType;
    bool isTangled;
};

struct Cloud {
    float x, y;
    float size;
    float speed;
};

struct Bird {
    float x, y;
    float speed;
    float wingPhase;
    bool direction;
};

struct Star {
    float x, y;
    float size;
    float brightness;
    float twinklePhase;
};

// ----------------------
// Scene data
// ----------------------
static std::vector<Building> buildings;
static std::vector<Alley> alleys;
static std::vector<Particle> smokeParticles;
static std::vector<Particle> fireParticles;
static std::vector<Particle> dustParticles;
static std::vector<ConstructionSite> constructionSites;
static std::vector<CableLine> cableLines;
static std::vector<Cloud> clouds;
static std::vector<Bird> birds;
static std::vector<Star> stars;

// ----------------------
// Helper functions (from original)
// ----------------------
static void rectFill(float x1, float y1, float x2, float y2) {
    glBegin(GL_QUADS);
    glVertex2f(x1, y1);
    glVertex2f(x2, y1);
    glVertex2f(x2, y2);
    glVertex2f(x1, y2);
    glEnd();
}

static void drawCircle(float x, float y, float radius, int segments = 16) {
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);
    for (int i = 0; i <= segments; i++) {
        float angle = 2.0f * M_PI * i / segments;
        glVertex2f(x + cos(angle) * radius, y + sin(angle) * radius);
    }
    glEnd();
}

// ----------------------
// Particles (from original)
// ----------------------
static void addSmoke(float x, float y) {
    Particle p;
    p.x = x + (rand() % 20 - 10);
    p.y = y;
    p.vx = (rand() % 10 - 5) * 0.1f;
    p.vy = 2.0f + (rand() % 10) * 0.1f;
    p.life = 1.0f;
    p.size = 5 + rand() % 9;
    float gray = 0.3f + (rand() % 40) / 100.0f;
    p.r = gray; p.g = gray; p.b = gray;
    smokeParticles.push_back(p);
}

static void addFire(float x, float y) {
    Particle p;
    p.x = x + (rand() % 15 - 7);
    p.y = y;
    p.vx = (rand() % 8 - 4) * 0.1f;
    p.vy = 1.0f + (rand() % 8) * 0.1f;
    p.life = 1.0f;
    p.size = 3 + rand() % 8;

    int colorType = rand() % 3;
    if (colorType == 0) {
        p.r = 1.0f; p.g = 0.3f; p.b = 0.0f;
    } else if (colorType == 1) {
        p.r = 1.0f; p.g = 0.6f; p.b = 0.0f;
    } else {
        p.r = 1.0f; p.g = 0.9f; p.b = 0.0f;
    }
    fireParticles.push_back(p);
}

static void addDust(float x, float y) {
    Particle p;
    p.x = x + (rand() % 30 - 15);
    p.y = y;
    p.vx = (rand() % 10 - 5) * 0.1f;
    p.vy = (rand() % 5) * 0.1f;
    p.life = 1.0f;
    p.size = 2 + rand() % 6;
    float brown = 0.6f + (rand() % 20) / 100.0f;
    p.r = brown; p.g = brown * 0.8f; p.b = brown * 0.6f;
    dustParticles.push_back(p);
}

static void updateParticles() {
    for (auto it = smokeParticles.begin(); it != smokeParticles.end();) {
        it->x += it->vx;
        it->y += it->vy;
        it->life -= 0.03f;
        it->size *= 1.01f;
        it->vy *= 0.99f;

        if (it->life <= 0.0f) {
            it = smokeParticles.erase(it);
        } else {
            ++it;
        }
    }

    for (auto it = fireParticles.begin(); it != fireParticles.end();) {
        it->x += it->vx;
        it->y += it->vy;
        it->life -= 0.02f;
        it->size *= 0.98f;

        if (it->life <= 0.0f) {
            it = fireParticles.erase(it);
        } else {
            ++it;
        }
    }

    for (auto it = dustParticles.begin(); it != dustParticles.end();) {
        it->x += it->vx;
        it->y += it->vy;
        it->life -= 0.005f;
        it->size *= 0.99f;

        if (it->life <= 0.0f) {
            it = dustParticles.erase(it);
        } else {
            ++it;
        }
    }
}

// ----------------------
// Celestial bodies (from original)
// ----------------------
static void drawSun() {
    float sunX = 650.0f;
    float sunY = 450.0f;
    float sunRadius = 35.0f;

    glColor4f(1.0f, 0.9f, 0.3f, 0.3f);
    for (int i = 0; i < 12; i++) {
        float angle = 2.0f * M_PI * i / 12.0f;
        float rayLength = sunRadius + 15.0f;
        float endX = sunX + cos(angle) * rayLength;
        float endY = sunY + sin(angle) * rayLength;

        glLineWidth(3.0f);
        glBegin(GL_LINES);
        glVertex2f(sunX + cos(angle) * sunRadius * 0.7f, sunY + sin(angle) * sunRadius * 0.7f);
        glVertex2f(endX, endY);
        glEnd();
    }

    for (int i = 0; i < 3; i++) {
        float radius = sunRadius * (1.0f - i * 0.2f);
        float intensity = 1.0f - i * 0.2f;
        glColor3f(1.0f, 0.9f * intensity, 0.2f * intensity);
        drawCircle(sunX, sunY, radius);
    }

    glColor3f(1.0f, 1.0f, 0.8f);
    drawCircle(sunX - sunRadius * 0.3f, sunY + sunRadius * 0.3f, sunRadius * 0.2f);
}

static void drawMoon() {
    float moonX = 650.0f;
    float moonY = 450.0f;
    float moonRadius = 25.0f;

    glColor3f(0.95f, 0.95f, 0.98f);
    drawCircle(moonX, moonY, moonRadius);

    glColor3f(0.85f, 0.85f, 0.9f);
    drawCircle(moonX - moonRadius * 0.3f, moonY + moonRadius * 0.2f, moonRadius * 0.15f);
    drawCircle(moonX + moonRadius * 0.2f, moonY - moonRadius * 0.3f, moonRadius * 0.12f);
    drawCircle(moonX + moonRadius * 0.4f, moonY + moonRadius * 0.1f, moonRadius * 0.08f);
    drawCircle(moonX - moonRadius * 0.1f, moonY - moonRadius * 0.4f, moonRadius * 0.1f);

    glColor4f(0.8f, 0.8f, 1.0f, 0.3f);
    drawCircle(moonX, moonY, moonRadius + 8.0f);
}

static void drawCloud(const Cloud& cloud) {
    float x = cloud.x;
    float y = cloud.y;
    float size = cloud.size;

    glColor3f(1.0f, 1.0f, 1.0f);
    drawCircle(x, y, size);
    drawCircle(x + size * 0.8f, y + size * 0.2f, size * 0.7f);
    drawCircle(x + size * 1.5f, y, size * 0.6f);
    drawCircle(x + size * 0.5f, y - size * 0.3f, size * 0.5f);
    drawCircle(x - size * 0.5f, y, size * 0.6f);
}

static void drawBird(const Bird& bird) {
    float x = bird.x;
    float y = bird.y;

    glColor3f(0.1f, 0.1f, 0.1f);
    float wingOffset = sin(bird.wingPhase) * 3.0f;

    if (bird.direction) {
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex2f(x, y);
        glVertex2f(x + 8.0f, y);
        glEnd();

        glBegin(GL_LINES);
        glVertex2f(x + 2.0f, y);
        glVertex2f(x - 2.0f, y + 4.0f + wingOffset);
        glVertex2f(x + 2.0f, y);
        glVertex2f(x + 6.0f, y + 3.0f + wingOffset);
        glEnd();
    } else {
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex2f(x, y);
        glVertex2f(x - 8.0f, y);
        glEnd();

        glBegin(GL_LINES);
        glVertex2f(x - 2.0f, y);
        glVertex2f(x + 2.0f, y + 4.0f + wingOffset);
        glVertex2f(x - 2.0f, y);
        glVertex2f(x - 6.0f, y + 3.0f + wingOffset);
        glEnd();
    }
}

static void drawStar(const Star& star) {
    float brightness = star.brightness * (0.8f + 0.4f * sin(star.twinklePhase));
    glColor3f(brightness, brightness, brightness);
    drawCircle(star.x, star.y, star.size);

    glColor4f(brightness, brightness, brightness, brightness * 0.7f);
    for (int i = 0; i < 4; i++) {
        float angle = 2.0f * M_PI * i / 4.0f + star.twinklePhase;
        float rayLength = star.size * 2.0f;
        glLineWidth(1.5f);
        glBegin(GL_LINES);
        glVertex2f(star.x, star.y);
        glVertex2f(star.x + cos(angle) * rayLength, star.y + sin(angle) * rayLength);
        glEnd();
    }
}

// ----------------------
// Cable system (from original)
// ----------------------
static void drawCablePole(float x, float height) {
    glColor3f(0.25f, 0.25f, 0.25f);
    glLineWidth(4.0f);
    glBegin(GL_LINES);
    glVertex2f(x, 0);
    glVertex2f(x, height);
    glEnd();

    glLineWidth(3.0f);
    glBegin(GL_LINES);
    glVertex2f(x - 12, height - 15);
    glVertex2f(x + 12, height - 15);
    glVertex2f(x - 10, height - 30);
    glVertex2f(x + 10, height - 30);
    glVertex2f(x - 8, height - 45);
    glVertex2f(x + 8, height - 45);
    glEnd();

    glColor3f(0.9f, 0.9f, 0.9f);
    float insulatorPositions[] = {-10, -5, 0, 5, 10};
    for (int i = 0; i < 5; i++) {
        drawCircle(x + insulatorPositions[i], height - 15, 2.0f, 8);
        drawCircle(x + insulatorPositions[i], height - 30, 2.0f, 8);
        drawCircle(x + insulatorPositions[i] * 0.8f, height - 45, 1.5f, 8);
    }

    glColor3f(0.4f, 0.4f, 0.4f);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    glVertex2f(x, height * 0.7f);
    glVertex2f(x - 25, 0);
    glVertex2f(x, height * 0.7f);
    glVertex2f(x + 25, 0);
    glEnd();
}

static void drawCableLine(const CableLine& cable) {
    if (cable.hasPole) {
        drawCablePole(cable.startX, cable.poleHeight);
    }

    float lineWidth;
    float r, g, b;

    switch (cable.cableType) {
        case 0:
            lineWidth = 3.0f;
            r = 0.1f; g = 0.1f; b = 0.1f;
            break;
        case 1:
            lineWidth = 2.0f;
            r = 0.3f; g = 0.3f; b = 0.3f;
            break;
        case 2:
            lineWidth = 1.0f;
            r = 0.6f; g = 0.6f; b = 0.6f;
            break;
        default:
            lineWidth = 2.0f;
            r = 0.3f; g = 0.3f; b = 0.3f;
    }

    glColor3f(r, g, b);
    glLineWidth(lineWidth);

    if (cable.isTangled) {
        glBegin(GL_LINE_STRIP);
        int segments = 30;
        for (int i = 0; i <= segments; i++) {
            float t = (float)i / segments;
            float x = cable.startX + t * (cable.endX - cable.startX);
            float wave1 = 15.0f * sin(t * M_PI * 3.0f);
            float wave2 = 8.0f * sin(t * M_PI * 7.0f + 1.0f);
            float wave3 = 5.0f * sin(t * M_PI * 12.0f + 2.0f);
            float y = cable.startY + t * (cable.endY - cable.startY) + wave1 + wave2 + wave3;
            glVertex2f(x, y);
        }
        glEnd();
    } else {
        glBegin(GL_LINE_STRIP);
        int segments = 20;
        for (int i = 0; i <= segments; i++) {
            float t = (float)i / segments;
            float x = cable.startX + t * (cable.endX - cable.startX);
            float sagDepth = 12.0f;
            float sag = sagDepth * (1.0f - cos(t * 2.0f * M_PI)) * 0.5f;
            float y = cable.startY + t * (cable.endY - cable.startY) - sag;
            glVertex2f(x, y);
        }
        glEnd();
    }

    glColor3f(0.8f, 0.8f, 0.8f);
    drawCircle(cable.startX, cable.startY, 2.0f, 8);
    drawCircle(cable.endX, cable.endY, 2.0f, 8);
}

// ----------------------
// Building drawing (from original)
// ----------------------
static void drawBuilding(const Building& b) {
    static std::mt19937 rng(std::random_device{}());
    auto randInt = [&](int min, int max) {
        std::uniform_int_distribution<int> dist(min, max);
        return dist(rng);
    };

    float shake = earthquakeActive ? sin(glutGet(GLUT_ELAPSED_TIME) / 50.0f + b.x) * 0.5f : 0.0f;
    float currentX = b.x + shake;

    float blinkEffect = 1.0f;
    if (b.blinking && earthquakeActive) {
        blinkEffect = (sin(blinkTimer * 5.0f) > 0.0f) ? 1.0f : 0.85f;
    }

    // Building base
    glBegin(GL_QUADS);
    if (b.isDamaged) {
        glColor3f(b.r * 0.6f * blinkEffect, b.g * 0.5f * blinkEffect, b.b * 0.5f * blinkEffect);
    } else {
        glColor3f(b.r * 0.8f * blinkEffect, b.g * 0.8f * blinkEffect, b.b * 0.8f * blinkEffect);
    }
    glVertex2f(currentX, 0);
    glVertex2f(currentX + b.width, 0);

    if (b.overcrowded) {
        float redTint = b.blinking ? 1.2f : 1.0f;
        glColor3f(b.r * 1.2f * redTint * blinkEffect, b.g * 0.9f * blinkEffect, b.b * 0.9f * blinkEffect);
    } else {
        glColor3f(b.r * blinkEffect, b.g * blinkEffect, b.b * blinkEffect);
    }
    glVertex2f(currentX + b.width, b.height);
    glVertex2f(currentX, b.height);
    glEnd();

    // Damage cracks
    if (b.isDamaged && earthquakeActive) {
        glColor3f(1.0f, 0.0f, 0.0f);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        for (int i = 0; i < 5; i++) {
            float crackX = currentX + static_cast<float>(randInt(0, static_cast<int>(b.width)));
            float crackY = static_cast<float>(randInt(0, static_cast<int>(b.height)));
            glVertex2f(crackX, crackY);
            glVertex2f(crackX + static_cast<float>(randInt(-7, 7)), crackY + static_cast<float>(randInt(-7, 7)));
        }
        glEnd();
    } else if (b.isDamaged) {
        glColor3f(0.3f, 0.3f, 0.3f);
        glLineWidth(1.5f);
        glBegin(GL_LINES);
        for (int i = 0; i < 3; i++) {
            float crackX = currentX + static_cast<float>(randInt(0, static_cast<int>(b.width)));
            glVertex2f(crackX, static_cast<float>(randInt(0, static_cast<int>(b.height))));
            glVertex2f(crackX + static_cast<float>(randInt(-5, 5)), static_cast<float>(randInt(0, static_cast<int>(b.height))));
        }
        glEnd();
    }

    float roofY = b.height;

    // Roof
    glColor3f(b.r * 0.6f * blinkEffect, b.g * 0.6f * blinkEffect, b.b * 0.6f * blinkEffect);
    rectFill(currentX - 2.0f, roofY, currentX + b.width + 2.0f, roofY + 5.0f);

    // Antenna
    if (b.hasAntenna) {
        glColor3f(0.3f, 0.3f, 0.3f);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        glVertex2f(currentX + b.width / 2.0f, roofY + 5.0f);
        glVertex2f(currentX + b.width / 2.0f, roofY + 25.0f);
        glEnd();

        if (b.blinking && earthquakeActive) {
            float lightIntensity = (sin(blinkTimer * 15.0f) > 0.0f) ? 1.0f : 0.2f;
            glColor3f(1.0f * lightIntensity, 0.0f, 0.0f);
        } else {
            glColor3f(0.8f, 0.8f, 0.0f);
        }
        drawCircle(currentX + b.width / 2.0f, roofY + 25.0f, 3.0f);
    }

    // Windows
    int windowCols = b.overcrowded ? 4 : 3;
    float wxSize = b.width / (windowCols + 1.0f);
    float wySize = b.height / (b.overcrowded ? 20.0f : 15.0f);
    int rows = static_cast<int>(b.height / (wySize * 2.0f));

    for (int i = 0; i < rows; i++) {
        for (int j = 0; j < windowCols; j++) {
            float wx1 = currentX + (j + 0.5f) * wxSize;
            float wy1 = (i * 2 + 1) * wySize;

            bool isLit = true;
            int idx = i * windowCols + j;
            if (idx < static_cast<int>(b.windowsLit.size())) {
                isLit = b.windowsLit[idx];
            }

            if (b.onFire) {
                glColor3f(1.0f, 0.3f, 0.0f);
            } else if (b.blinking && earthquakeActive) {
                float windowBlink = 0.9f + 0.1f * sin(blinkTimer * 3.0f + static_cast<float>(i + j));
                glColor3f(1.0f * windowBlink, 0.5f * windowBlink, 0.0f);
            } else if (!isLit) {
                glColor3f(0.05f, 0.05f, 0.05f);
            } else {
                float brightness = dayNightToggle ? 0.8f : 0.3f;
                if (b.overcrowded) brightness *= 1.2f;
                glColor3f(1.0f * brightness, 1.0f * brightness, 0.8f * brightness);
            }

            rectFill(wx1, wy1, wx1 + wxSize * 0.7f, wy1 + wySize * 0.7f);

            glColor3f(0.1f, 0.1f, 0.1f);
            glLineWidth(1.0f);
            glBegin(GL_LINE_LOOP);
            glVertex2f(wx1, wy1);
            glVertex2f(wx1 + wxSize * 0.7f, wy1);
            glVertex2f(wx1 + wxSize * 0.7f, wy1 + wySize * 0.7f);
            glVertex2f(wx1, wy1 + wySize * 0.7f);
            glEnd();

            if (b.onFire && isLit && randInt(0, 3) == 0) {
                addFire(wx1 + wxSize * 0.35f, wy1);

                //Smoke rate
                if (randInt(0, 5) == 0) {
                    addSmoke(wx1 + wxSize * 0.35f, wy1 + wySize * 0.7f);
                }
            }

            if (b.isDamaged && earthquakeActive && randInt(0, 4) == 0) {
                addDust(wx1 + wxSize * 0.35f, wy1);
            } else if (b.isDamaged && randInt(0, 19) == 0) {
                addDust(wx1 + wxSize * 0.35f, wy1);
            }
        }
    }
}

static void drawAlley(const Alley& a) {
    float alleyDarkness = dayNightToggle ? 0.2f : 0.1f;

    float alleyWidth = a.isNarrow ? a.width * 0.6f : a.width;
    glColor3f(alleyDarkness * 0.5f, alleyDarkness * 0.5f, alleyDarkness * 0.7f);
    rectFill(a.x, 0, a.x + alleyWidth, 80);

    if (a.hasGarbage) {
        glColor3f(0.2f, 0.15f, 0.1f);
        int garbagePiles = a.isNarrow ? 3 : 2;
        for (int i = 0; i < garbagePiles; i++) {
            float garbageX = a.x + alleyWidth * (0.2f + 0.3f * i);
            drawCircle(garbageX, 15 + rand() % 10, 6.0f + rand() % 4);
        }
    }

    if (a.blocked) {
        float blockBlink = earthquakeActive ? (sin(blinkTimer * 15.0f) > 0.0f ? 1.0f : 0.5f) : 1.0f;
        glColor3f(0.7f * blockBlink, 0.0f, 0.0f);
        rectFill(a.x, 30, a.x + alleyWidth, 60);

        glColor3f(1.0f * blockBlink, 1.0f * blockBlink, 1.0f * blockBlink);
        glLineWidth(2.0f);
        glBegin(GL_LINES);
        for (float y = 35; y < 60; y += 8) {
            glVertex2f(a.x, y);
            glVertex2f(a.x + alleyWidth, y + 4);
        }
        glEnd();
    }
}

static void drawConstructionSite(const ConstructionSite& site) {
    glColor3f(0.4f, 0.3f, 0.2f);
    rectFill(site.x, 0, site.x + site.width, 50);

    float progressHeight = 50 + site.constructionProgress * 3;
    glColor3f(0.5f, 0.5f, 0.5f);
    glLineWidth(2.0f);
    glBegin(GL_LINES);
    glVertex2f(site.x + 5, 50); glVertex2f(site.x + 5, progressHeight);
    glVertex2f(site.x + site.width - 5, 50); glVertex2f(site.x + site.width - 5, progressHeight);
    for (float h = 60; h < progressHeight; h += 15) {
        glVertex2f(site.x + 5, h); glVertex2f(site.x + site.width - 5, h);
    }
    glEnd();

    if (site.hasCrane) {
        glColor3f(0.3f, 0.3f, 0.3f);
        glLineWidth(3.0f);
        glBegin(GL_LINES);
        glVertex2f(site.x + site.width/2, progressHeight);
        glVertex2f(site.x + site.width/2, progressHeight + 50);
        glVertex2f(site.x + site.width/2, progressHeight + 40);
        glVertex2f(site.x + site.width/2 + 40, progressHeight + 40);
        glVertex2f(site.x + site.width/2 + 30, progressHeight + 40);
        glVertex2f(site.x + site.width/2 + 30, progressHeight + 20);
        glEnd();
    }
}

static void drawParticles() {
    for (const auto& p : smokeParticles) {
        glColor4f(p.r, p.g, p.b, p.life * 0.6f);
        drawCircle(p.x, p.y, p.size);
    }

    for (const auto& p : fireParticles) {
        glColor4f(p.r, p.g, p.b, p.life);
        drawCircle(p.x, p.y, p.size);
    }

    for (const auto& p : dustParticles) {
        glColor4f(p.r, p.g, p.b, p.life * 0.4f);
        drawCircle(p.x, p.y, p.size);
    }
}

// ----------------------
// Animation updates
// ----------------------
static void updateClouds() {
    for (auto& cloud : clouds) {
        cloud.x += cloud.speed;
        if (cloud.x > 850) {
            cloud.x = -50;
            cloud.y = 450 + rand() % 100;
        }
    }
}

static void updateBirds() {
    for (auto& bird : birds) {
        bird.x += bird.speed;
        bird.wingPhase += 0.3f;

        if (bird.direction && bird.x > 850) {
            bird.x = -50;
        } else if (!bird.direction && bird.x < -50) {
            bird.x = 850;
        }
    }
}

static void updateStars() {
    for (auto& star : stars) {
        star.twinklePhase += 0.05f;
    }
}

// ----------------------
// Timer function (FIXED - remove static)
// ----------------------
void oc_timer(int) {
    if (!animationActive) return;

    blinkTimer += 0.05f;
    cloudTimer += 0.05f;
    birdTimer += 0.05f;
    starTimer += 0.05f;
    quakePhase += 0.05f;

    if (earthquakeToggle) {
        earthquakeActive = true;
        if (rand() % 30 == 0) {
            for (auto& building : buildings) {
                if (rand() % 4 == 0) {
                    building.blinking = true;
                }
            }
        }
    } else {
        earthquakeActive = false;
        for (auto& building : buildings) {
            building.blinking = false;
        }
    }

    if (dayNightToggle) {
        updateClouds();
        updateBirds();
    } else {
        updateStars();
    }

    updateParticles();

    glutPostRedisplay();
    glutTimerFunc(16, oc_timer, 0);
}

// ----------------------
// Initialization (from original)
// ----------------------
static void initClouds() {
    for (int i = 0; i < 8; i++) {
        Cloud cloud;
        cloud.x = rand() % 800;
        cloud.y = 450 + rand() % 120;
        cloud.size = 15 + rand() % 20;
        cloud.speed = 0.3f + (rand() % 10) * 0.1f;
        clouds.push_back(cloud);
    }
}

static void initBirds() {
    for (int i = 0; i < 12; i++) {
        Bird bird;
        bird.x = rand() % 800;
        bird.y = 350 + rand() % 100;
        bird.speed = (rand() % 3 + 2) * (rand() % 2 == 0 ? 1.0f : -1.0f);
        bird.wingPhase = rand() % 100 * 0.1f;
        bird.direction = (bird.speed > 0);
        birds.push_back(bird);
    }
}

static void initStars() {
    for (int i = 0; i < 80; i++) {
        Star star;
        star.x = 20 + rand() % 760;
        star.y = 300 + rand() % 250;
        star.size = 1.0f + (rand() % 10) * 0.2f;
        star.brightness = 0.5f + (rand() % 50) * 0.01f;
        star.twinklePhase = rand() % 100 * 0.1f;
        stars.push_back(star);
    }
}

static void initCableLines() {
    srand(time(0));

    for (int i = 0; i < 8; i++) {
        CableLine cable;
        cable.startX = 50 + i * 100;
        cable.startY = 220 + rand() % 30;
        cable.endX = cable.startX + 120 + rand() % 50;
        cable.endY = cable.startY + (rand() % 40 - 20);
        cable.hasPole = true;
        cable.poleHeight = 250 + rand() % 40;
        cable.cableType = 0;
        cable.isTangled = false;
        cableLines.push_back(cable);
    }

    for (int i = 0; i < 15; i++) {
        CableLine cable;
        cable.startX = 30 + i * 50 + (rand() % 30 - 15);
        cable.startY = 180 + rand() % 50;
        cable.endX = cable.startX + 80 + rand() % 40;
        cable.endY = cable.startY + (rand() % 60 - 30);
        cable.hasPole = (rand() % 4 == 0);
        cable.poleHeight = 200 + rand() % 30;
        cable.cableType = 1;
        cable.isTangled = (rand() % 3 == 0);
        cableLines.push_back(cable);
    }

    for (int i = 0; i < 20; i++) {
        CableLine cable;
        cable.startX = 20 + i * 40 + (rand() % 25 - 12);
        cable.startY = 150 + rand() % 70;
        cable.endX = cable.startX + 60 + rand() % 30;
        cable.endY = cable.startY + (rand() % 80 - 40);
        cable.hasPole = false;
        cable.poleHeight = 0;
        cable.cableType = 2;
        cable.isTangled = (rand() % 2 == 0);
        cableLines.push_back(cable);
    }
}

static void initBuildings() {
    srand(time(0));

    for (int i = 0; i < 50; i++) {
        Building b;
        b.x = i * 16 + (rand() % 8 - 4);
        b.width = 14 + rand() % 8;
        b.height = 120 + rand() % 180;
        b.r = 0.2f + (rand() % 50) / 100.0f;
        b.g = 0.2f + (rand() % 50) / 100.0f;
        b.b = 0.2f + (rand() % 50) / 100.0f;
        b.onFire = false;
        b.hasAntenna = (rand() % 6 == 0);
        b.windowPattern = rand() % 3;
        b.isDamaged = (rand() % 10 == 0);
        b.overcrowded = (rand() % 3 == 0);
        b.illegalFloors = b.overcrowded ? (1 + rand() % 3) : 0;
        b.blinking = false;

        int windowCols = b.overcrowded ? 4 : 3;
        float wxSize = b.width / (windowCols + 1.0f);
        float wySize = b.height / (b.overcrowded ? 20.0f : 15.0f);
        int rows = (int)(b.height / (wySize * 2));
        b.windowsLit.clear();
        b.windowsLit.reserve(rows * windowCols);
        for (int rr = 0; rr < rows; rr++) {
            for (int cc = 0; cc < windowCols; cc++) {
                bool lit = true;
                if (rand() % (b.windowPattern == 0 ? 8 : 12) == 0) {
                    lit = false;
                }
                if (b.isDamaged && (rand() % 4 == 0)) {
                    lit = false;
                }
                b.windowsLit.push_back(lit);
            }
        }

        buildings.push_back(b);
    }

    for (int i = 0; i < 6; i++) {
        Alley a;
        a.x = 120 + i * 200 + (rand() % 40 - 20);
        a.width = 10 + rand() % 8;
        a.blocked = (rand() % 4 == 0);
        a.hasGarbage = (rand() % 3 == 0);
        a.isNarrow = (rand() % 2 == 0);
        alleys.push_back(a);
    }

    for (int i = 0; i < 3; i++) {
        ConstructionSite site;
        site.x = 200 + i * 250 + (rand() % 60 - 30);
        site.width = 20 + rand() % 15;
        site.constructionProgress = rand() % 20;
        site.hasCrane = (rand() % 2 == 0);
        constructionSites.push_back(site);
    }

    initCableLines();
    initClouds();
    initBirds();
    initStars();
}

// ----------------------
// Public API functions
// ----------------------
void initOvercrowding() {
    srand((unsigned)time(NULL));
    animationActive = false;
    earthquakeActive = false;
    earthquakeToggle = false;
    dayNightToggle = true;
    blinkTimer = cloudTimer = birdTimer = starTimer = 0.0f;
    initBuildings();
    smokeParticles.clear();
    fireParticles.clear();
    dustParticles.clear();
}

void displayOvercrowding() {
    glClear(GL_COLOR_BUFFER_BIT);

    // Sky with day/night cycle
    float skyR, skyG, skyB;
    if (dayNightToggle) {
        skyR = 0.5f; skyG = 0.7f; skyB = 0.9f;
    } else {
        skyR = 0.02f; skyG = 0.02f; skyB = 0.1f;
    }

    glColor3f(skyR, skyG, skyB);
    rectFill(0, 0, 800, 600);

    // Celestial bodies first
    if (dayNightToggle) {
        drawSun();
    } else {
        drawMoon();
    }

    // Draw stars at night
    if (!dayNightToggle) {
        for (const auto& star : stars) {
            drawStar(star);
        }
    }

    // Draw clouds and birds during day
    if (dayNightToggle) {
        for (const auto& cloud : clouds) {
            drawCloud(cloud);
        }
        for (const auto& bird : birds) {
            drawBird(bird);
        }
    }

    // Smog layer
    // Smog layer - FIXED COORDINATES
    if (dayNightToggle) {
        glColor4f(0.5f, 0.7f, 0.9f, 0.3f);
    } else {
        glColor4f(0.1f, 0.1f, 0.1f, 0.3f);
    }
    rectFill(0, 100, 800, 280);  // Fixed: 100 to 280 (not window relative)

    // Draw cable lines
    for (const auto& cable : cableLines) {
        drawCableLine(cable);
    }

    // Draw buildings first (so road appears in front)
    for (const auto& building : buildings) {
        drawBuilding(building);
    }

    // Draw alleys next
    for (const auto& alley : alleys) {
        drawAlley(alley);
    }

    // Draw construction sites
    for (const auto& site : constructionSites) {
        drawConstructionSite(site);
    }

    // Now draw the street ground (road surface) in front
    float groundDarkness = dayNightToggle ? 0.15f : 0.08f;
    glColor3f(groundDarkness, groundDarkness, groundDarkness);
    rectFill(0, 0, 800, 40);

    // Road markings on top of the street
    float roadMarkBrightness = dayNightToggle ? 0.6f : 0.3f;
    glColor3f(roadMarkBrightness, roadMarkBrightness, roadMarkBrightness);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (float x = 20; x < 780; x += 40) {
        glVertex2f(x, 20);
        glVertex2f(x + 20, 20);
    }
    glEnd();

    // Draw particles on top
    drawParticles();

    // Earthquake warning if active
    if (earthquakeActive) {
        float textBlink = (sin(blinkTimer * 15.0f) > 0.0f) ? 1.0f : 0.3f;
        glColor3f(1.0f * textBlink, 0.0f, 0.0f);
        glRasterPos2f(250, 550);
        const char* warning = "EARTHQUAKE! BUILDINGS AT RISK!";
        for (const char* c = warning; *c != '\0'; c++) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, *c);
        }
    }

    // Display status information
    glColor3f(1.0f, 1.0f, 1.0f);

    glRasterPos2f(10, 570);
    if (earthquakeActive) {
        const char* status = "EARTHQUAKE: ON (Press 'e' to turn off) - BUILDINGS BLINKING!";
        for (const char* c = status; *c != '\0'; c++) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
        }
    } else {
        const char* status = "EARTHQUAKE: OFF (Press 'e' to turn on)";
        for (const char* c = status; *c != '\0'; c++) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
        }
    }

    glRasterPos2f(10, 550);
    if (dayNightToggle) {
        const char* timeStatus = "TIME: DAY (Press 't' for night)";
        for (const char* c = timeStatus; *c != '\0'; c++) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
        }
    } else {
        const char* timeStatus = "TIME: NIGHT (Press 't' for day)";
        for (const char* c = timeStatus; *c != '\0'; c++) {
            glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
        }
    }

    glRasterPos2f(10, 530);
    const char* controls = "Controls: 'e'=earthquake, 't'=day/night, 'f'=fire, arrow keys=change scene";
    for (const char* c = controls; *c != '\0'; c++) {
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, *c);
    }

    glutSwapBuffers();
}

void startOvercrowdingAnimation() {
    if (animationActive) return;
    animationActive = true;
    glutTimerFunc(0, oc_timer, 0);
}

void stopOvercrowdingAnimation() {
    animationActive = false;
}

void overcrowdingHandleKeyboard(unsigned char key, int, int) {
    switch (key) {
        case 't': case 'T':
            dayNightToggle = !dayNightToggle;
            break;
        case 'e': case 'E':
            earthquakeToggle = !earthquakeToggle;
            break;
        case 'f': case 'F':
            if (!buildings.empty()) {
                int index = rand() % buildings.size();
                buildings[index].onFire = true;
            }
            break;
    }
    glutPostRedisplay();
}

void reshapeOvercrowding(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0.0, 800.0, 0.0, 600.0);  // Fixed 800x600 coordinates
    glMatrixMode(GL_MODELVIEW);
}