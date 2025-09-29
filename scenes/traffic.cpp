
#include "traffic.h"
#include <GLUT/glut.h>
#include "../libs/stb_image.h"
#include <iostream>
#include <vector>
#include <algorithm>
#define MINIAUDIO_IMPLEMENTATION
#include "../libs/miniaudio.h"

/************************************************************
 * SCENE SIZE (dynamic, updated on reshape)
 *  - SCENE_WIDTH  : width of the OpenGL viewport
 *  - SCENE_HEIGHT : height of the OpenGL viewport
 *  Modify: affects the drawing scale & object positioning
 ************************************************************/
static int SCENE_WIDTH = 1520;
static int SCENE_HEIGHT = 920;

/************************************************************
 * GLOBAL TEXTURE & AUDIO HANDLES
 *  - All object textures (road, walkway, vehicles, etc.)
 *  - Audio engine + looping traffic sound
 *  Modify: change texture IDs or sound file path
 ************************************************************/
GLuint roadTex, walkwayTex, pedestrianLightTex, busStationTex, buildingTex, sunTex, cloudTex, birdTex;
GLuint vehicleTex[6];
static ma_engine* gAudioEngine = nullptr; // pointer to global engine
static ma_sound trafficSound;
static bool audioInitialized = false;


/************************************************************
 * VEHICLE STRUCT
 * Represents a single car/bus/van in the scene
 * Key Fields:
 *  - type       : determines which texture (vehicleTex)
 *  - (x, y)     : position
 *  - (w, h)     : dimensions in pixels
 *  - speed      : forward speed (pixels/sec)
 *  - stopped    : true if stopped by a "jam event"
 *  - jammed     : true if blocked by another vehicle
 *  - stopTimer  : countdown (seconds) before moving again
 ************************************************************/
struct Vehicle {
    int type;
    float x, y;
    float w, h;
    float speed;        // max speed (pixels/sec)

    bool stopped = false;   // true = currently stopped by a jam event
    bool jammed  = false;   // true = blocked by another car
    float stopTimer = 0.0f; // seconds remaining if stopped
};

static std::vector<Vehicle> vehicles;

/************************************************************
 * TUNABLE PARAMETERS (main knobs to tweak simulation)
 *  - LANE_Y_EPS        : tolerance for grouping cars into a lane
 *  - MIN_GAP           : min horizontal gap between cars
 *  - SPAWN_GAP         : spacing between cars when spawned/wrapped
 *  - WRAP_MARGIN       : margin for vehicle wrap-around to left
 *  - INITIAL_LEFT_MARGIN : starting offset for initial spawn
 ************************************************************/
const float LANE_Y_EPS = 16.0f;      // grouping tolerance for lanes
const float MIN_GAP = 24.0f;         // minimum horizontal gap between vehicles (pixels)
const float SPAWN_GAP = 180.0f;      // gap between vehicles when spawning / wrapping
const float WRAP_MARGIN = 120.0f;    // used to define threshold (will be added to width)
const float INITIAL_LEFT_MARGIN = -50.0f;    // starting left anchor for initial spawn

/************************************************************
 * CLOUDS & BIRDS (decorative animated sprites)
 *  - Clouds: drift slowly
 *  - Birds: fly faster
 *  Modify: adjust speeds in timerTraffic()
 ************************************************************/
struct Cloud { float x, y, w, h; };
static Cloud clouds[3];

struct Bird { float x, y, w, h; };
static Bird birds[3];

/************************************************************
 * TIMING STATE
 *  - prevTime        : last frame timestamp
 *  - jamTimer        : accumulates elapsed time
 *  - nextJamInterval : randomized delay until next jam event
 *  Modify: affects how often traffic jams occur
 ************************************************************/
static float prevTime = 0.0f;
static float jamTimer = 0.0f;
static float nextJamInterval = 4.0f + (rand() % 4); // initial 4..7 seconds

/************************************************************
 * TEXTURE LOADING
 * loadTextureLocal() : loads PNG/JPG into OpenGL texture
 * Usage: called in initTraffic() for all assets
 ************************************************************/
static GLuint loadTextureLocal(const char* filename) {
    int w, h, channels;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(filename, &w, &h, &channels, 4);
    if (!data) {
        std::cerr << "Failed to load: " << filename << "\n";
        return 0;
    }
    GLuint tex;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    stbi_image_free(data);
    return tex;
}

/************************************************************
 * DRAWING UTILITIES
 * - drawSpriteLocal()        : draws a textured quad
 * - drawTiledSpriteLocal()   : repeats texture across width
 * - drawZebraCrossingLocal() : draws perspective-style crosswalk
 * - drawGradientSkyLocal()   : creates gradient background
 ************************************************************/
static void drawSpriteLocal(GLuint tex, float x, float y, float width, float height) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, tex);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBegin(GL_QUADS);
    glTexCoord2f(0,0); glVertex2f(x, y);
    glTexCoord2f(1,0); glVertex2f(x + width, y);
    glTexCoord2f(1,1); glVertex2f(x + width, y + height);
    glTexCoord2f(0,1); glVertex2f(x, y + height);
    glEnd();
}

static void drawTiledSpriteLocal(GLuint tex, float x, float y, float width, float height, int repeatsX) {
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, tex);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    float tileWidth = width / repeatsX;
    for (int i = 0; i < repeatsX; i++) {
        glBegin(GL_QUADS);
        glTexCoord2f(0,0); glVertex2f(x + i*tileWidth, y);
        glTexCoord2f(1,0); glVertex2f(x + (i+1)*tileWidth, y);
        glTexCoord2f(1,1); glVertex2f(x + (i+1)*tileWidth, y + height);
        glTexCoord2f(0,1); glVertex2f(x + i*tileWidth, y + height);
        glEnd();
    }
}

static void drawZebraCrossingLocal(float roadY, float roadHeight,
                       float crosswalkX, int numStripes,
                       float stripeHeight, float gap,
                       float bottomWidth, float topWidth,
                       float r, float g, float b) {
    glDisable(GL_TEXTURE_2D);
    glColor3f(r, g, b);
    float startY = roadY;

    for (int i = 0; i < numStripes; i++) {
        float yBottom = startY + i * (stripeHeight + gap);
        float yTop    = yBottom + stripeHeight;

        float tBottom = (yBottom - roadY) / roadHeight;
        float tTop    = (yTop - roadY) / roadHeight;

        float widthBottom = bottomWidth - (bottomWidth - topWidth) * tBottom;
        float widthTop    = bottomWidth - (bottomWidth - topWidth) * tTop;

        float xCenter = crosswalkX + bottomWidth / 2.0f;

        glBegin(GL_QUADS);
        glVertex2f(xCenter - widthBottom/2, yBottom);
        glVertex2f(xCenter + widthBottom/2, yBottom);
        glVertex2f(xCenter + widthTop/2,    yTop);
        glVertex2f(xCenter - widthTop/2,    yTop);
        glEnd();
    }
    glColor3f(1.0f, 1.0f, 1.0f);
    glEnable(GL_TEXTURE_2D);
}

static void drawGradientSkyLocal(float x, float y, float width, float height,
                     float rTop, float gTop, float bTop,
                     float rBottom, float gBottom, float bBottom) {
    glDisable(GL_TEXTURE_2D);
    glBegin(GL_QUADS);
    glColor3f(rBottom, gBottom, bBottom);
    glVertex2f(x, y);
    glVertex2f(x + width, y);
    glColor3f(rTop, gTop, bTop);
    glVertex2f(x + width, y + height);
    glVertex2f(x, y + height);
    glEnd();
    glEnable(GL_TEXTURE_2D);
    glColor3f(1,1,1);
}

/************************************************************
 * VEHICLE LOGIC (init, update, wrap)
 * - initVehiclesLocal() : spawns initial vehicles in lanes
 * - updateVehiclesLocal(): updates positions, handles jams
 *
 * KEY PARAMETERS TO MODIFY BEHAVIOR:
 *  - Vehicle::speed        : changes how fast cars move
 *  - SPAWN_GAP             : changes spacing of cars
 *  - MIN_GAP               : changes following distance
 *  - stopTimer (6..9 sec)  : how long jams last
 *  - nextJamInterval       : how frequently jams appear
 ************************************************************/
static void initVehiclesLocal() {
    vehicles.clear();
    srand((unsigned int)time(NULL));

    /**********************
     * Top lane cars (moved higher to avoid vertical overlap)
     **********************/
    float wTop[]   = {130, 160, 160, 120, 160, 150}; // scaled down
    float hTop[]   = {70, 100, 100, 80, 90,  85};
    float startYTop = 320.0f; // moved up so top/bottom cars can't vertically overlap

    // Alternate types so top lane looks different
    int typeTop[] = {5, 4, 3, 2, 1, 0};

    // Spawn the top-lane cars off-screen left, staggered
    float spawnLeft = INITIAL_LEFT_MARGIN; // right-side anchor for placing next car
    for (int i = 0; i < 6; i++) {
        Vehicle v;
        v.type = typeTop[i];
        v.w = wTop[i];
        v.h = hTop[i];
        v.y = startYTop-100;
        v.speed = 60 + (rand() % 41); // 40..100? keeps 60..100 but consistent with prior
        // place current car such that its right-edge is at spawnLeft (so it is off-screen)
        v.x = spawnLeft - v.w;
        // move spawn anchor further left for the next car
        spawnLeft = v.x - SPAWN_GAP;
        vehicles.push_back(v);
    }

    /**********************
     * Bottom lane cars
     **********************/
    float wBottom[]   = {230, 230, 170, 250, 250, 200};
    float hBottom[]   = {140, 150, 140, 170, 160, 130};
    float startYBot = 100.0f;

    float spawnLeftBot = INITIAL_LEFT_MARGIN;
    for (int i = 0; i < 6; i++) {
        Vehicle v;
        v.type = i;
        v.w = wBottom[i];
        v.h = hBottom[i];
        v.y = startYBot;
        v.speed = 60 + (rand() % 41); // 60..100
        v.x = spawnLeftBot - v.w;
        spawnLeftBot = v.x - SPAWN_GAP;
        vehicles.push_back(v);
    }

    // init cloud and bird arrays (positions relative to scene size)
    clouds[0] = {200.0f, (float)SCENE_HEIGHT - 120.0f, 180.0f, 60.0f};
    clouds[1] = {600.0f, (float)SCENE_HEIGHT - 100.0f, 220.0f, 80.0f};
    clouds[2] = {1000.0f, (float)SCENE_HEIGHT - 130.0f, 160.0f, 90.0f};

    birds[0] = {300.0f, (float)SCENE_HEIGHT - 120.0f, 50.0f, 40.0f};
    birds[1] = {800.0f, (float)SCENE_HEIGHT - 114.0f, 60.0f, 45.0f};
    birds[2] = {1200.0f, (float)SCENE_HEIGHT - 180.0f, 55.0f, 42.0f};
}


static void updateVehiclesLocal(float dt) {
    jamTimer += dt;

    // 1) Clear expired stops
    for (auto &v : vehicles) {
        if (v.stopped) {
            v.stopTimer -= dt;
            if (v.stopTimer <= 0.0f) {
                v.stopped = false;
                v.jammed = false;
            }
        }
    }

    // 2) Periodically create a jam by stopping one on-screen vehicle (if any)
    if (jamTimer >= nextJamInterval) {
        jamTimer = 0.0f;
        nextJamInterval = 2.0f + (rand() % 6); // next 2..7s (adjustable)

        // pick a random candidate that is on-screen and not already stopped
        std::vector<int> candidates;
        for (size_t i = 0; i < vehicles.size(); ++i) {
            if (!vehicles[i].stopped && vehicles[i].x > 20 && vehicles[i].x < SCENE_WIDTH - 100) {
                candidates.push_back((int)i);
            }
        }
        if (!candidates.empty()) {
            int pick = candidates[rand() % candidates.size()];
            vehicles[pick].stopped = true;
            vehicles[pick].stopTimer = 6.0f + (rand() % 4); // 6..9s stop (you can change this)
            // mark jammed so followers respect this immediately
            vehicles[pick].jammed = true;
        }
    }

    // 3) Group vehicles into lanes by Y (tolerance)
    std::vector<float> laneYs;                      // representative y for each lane
    std::vector<std::vector<int>> laneGroups;       // indices of vehicles per lane

    for (size_t i = 0; i < vehicles.size(); ++i) {
        float vy = vehicles[i].y;
        bool placed = false;
        for (size_t g = 0; g < laneYs.size(); ++g) {
            if (fabs(vy - laneYs[g]) <= LANE_Y_EPS) {
                laneGroups[g].push_back((int)i);
                placed = true;
                break;
            }
        }
        if (!placed) {
            laneYs.push_back(vy);
            laneGroups.push_back(std::vector<int>{(int)i});
        }
    }

    // 4) For each lane: sort by x ascending (left -> right), then process movement
    for (size_t g = 0; g < laneGroups.size(); ++g) {
        auto &group = laneGroups[g];
        if (group.empty()) continue;

        // Build vector of pairs (x, idx) and sort ascending
        std::vector<std::pair<float,int>> arr;
        arr.reserve(group.size());
        for (int idx : group) arr.emplace_back(vehicles[idx].x, idx);
        std::sort(arr.begin(), arr.end(), [](const std::pair<float,int>& a, const std::pair<float,int>& b) {
            return a.first < b.first;
        });

        // Process from FRONT -> BACK (rightmost -> leftmost)
        for (int k = (int)arr.size() - 1; k >= 0; --k) {
            int idx = arr[k].second;
            Vehicle &v = vehicles[idx];

            if (v.stopped) {
                // stopped vehicles don't move; they block followers
                v.jammed = true;
                continue;
            }

            float maxMove = v.speed * dt; // how far it *would* move
            // find front vehicle index (the next one to the right)
            int frontIdx = -1;
            if (k + 1 < (int)arr.size()) frontIdx = arr[k+1].second;

            float allowed = maxMove;
            if (frontIdx != -1) {
                Vehicle &front = vehicles[frontIdx];
                // compute available free distance before violating MIN_GAP
                float freeDist = front.x - (v.x + v.w) - MIN_GAP;
                if (freeDist < 0.0f) freeDist = 0.0f;
                // clamp move to not exceed freeDist
                allowed = std::min(maxMove, freeDist);
                // if the front is stopped/jammed and we're right behind them, ensure we stop
                if (front.stopped || front.jammed) {
                    // if we can't move fully and are too close, mark jammed
                    if (freeDist <= 0.0f) {
                        allowed = 0.0f;
                        v.jammed = true;
                    }
                }
            }

            // move the vehicle by allowed distance
            v.x += allowed;

            // if it couldn't move full speed, it's in jammed state
            if (allowed + 1e-3f < maxMove) v.jammed = true;
            else v.jammed = false;
        }

        // 5) After movement, enforce strict non-overlap (left->right pass)
        //    This corrects tiny numerical/ordering issues and guarantees MIN_GAP
        std::vector<std::pair<float,int>> arr2;
        arr2.reserve(arr.size());
        for (auto &p : arr) arr2.push_back({vehicles[p.second].x, p.second});
        std::sort(arr2.begin(), arr2.end(), [](const auto &a, const auto &b){ return a.first < b.first; });

        for (size_t k = 1; k < arr2.size(); ++k) {
            int leftIdx = arr2[k-1].second;
            int curIdx  = arr2[k].second;
            Vehicle &leftV = vehicles[leftIdx];
            Vehicle &curV  = vehicles[curIdx];
            float desiredMinX = leftV.x + leftV.w + MIN_GAP;
            if (curV.x < desiredMinX) {
                curV.x = desiredMinX;
                curV.jammed = true;
            }
        }
    } // end per-lane

    // 6) Wrapping: any vehicle beyond right threshold is moved to the leftmost side of its lane
    float WRAP_THRESHOLD = (float)SCENE_WIDTH + WRAP_MARGIN;
    for (size_t i = 0; i < vehicles.size(); ++i) {
        Vehicle &v = vehicles[i];
        if (v.x <= WRAP_THRESHOLD) continue;

        // find leftmost x in same lane excluding this vehicle
        float minX = 1e20f;
        bool found = false;
        for (size_t j = 0; j < vehicles.size(); ++j) {
            if (i == j) continue;
            if (fabs(vehicles[j].y - v.y) <= LANE_Y_EPS) {
                found = true;
                if (vehicles[j].x < minX) minX = vehicles[j].x;
            }
        }

        if (found) {
            // place left of leftmost by spawn gap (ensures sequential entry from left)
            v.x = minX - v.w - SPAWN_GAP;
        } else {
            // no other vehicle in lane, place a fresh one off-screen left
            v.x = -v.w - SPAWN_GAP;
        }

        // ensure we are not accidentally overlapping due to float edge-cases:
        // if any vehicle ends up too close to another (rare), push further left
        bool adjusted;
        do {
            adjusted = false;
            for (size_t j = 0; j < vehicles.size(); ++j) {
                if (i == j) continue;
                if (fabs(vehicles[j].y - v.y) <= LANE_Y_EPS) {
                    // If this one is to the right of j, ensure gap; else ensure gap for the other
                    if (v.x + v.w + MIN_GAP > vehicles[j].x && v.x < vehicles[j].x) {
                        // move v further left
                        v.x = vehicles[j].x - v.w - MIN_GAP;
                        adjusted = true;
                    }
                }
            }
        } while (adjusted);
    }
}

/************************************************************
 * DRAW VEHICLES (render all active cars)
 ************************************************************/
static void drawVehiclesLocal() {
    for (auto &v : vehicles) {
        if (v.type >= 0 && v.type < 6 && vehicleTex[v.type] != 0) {
            drawSpriteLocal(vehicleTex[v.type], v.x, v.y, v.w, v.h);
        }
    }
}

/************************************************************
 * DISPLAY FUNCTION (full scene rendering)
 * Draw order:
 *  1. Clear screen + gradient sky
 *  2. Sun, clouds, birds
 *  3. Buildings, road, walkway, zebra crossing
 *  4. Bus station + pedestrian lights
 *  5. Vehicles
 *  Modify: change textures, sizes, and ordering here
 ************************************************************/
void displayTraffic() {
    // Clear
    glClearColor(0.3f, 0.6f, 1.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    // Gradient sky band
    float skylineHeight = SCENE_HEIGHT * 0.15f;
    drawGradientSkyLocal(0, (float)SCENE_HEIGHT - skylineHeight, (float)SCENE_WIDTH, skylineHeight,
                    0.6f, 0.8f, 1.0f,
                    0.3f, 0.6f, 1.0f);

    // Sun
    float sunX = 70.0f; // original used WIDTH - 1450 which is effectively 70
    float sunY = (float)SCENE_HEIGHT - 120.0f;
    float sunSize = 100.0f;
    if (sunTex) drawSpriteLocal(sunTex, sunX, sunY, sunSize, sunSize);

    // Clouds
    for (int i = 0; i < 3; i++) {
        if (cloudTex) drawSpriteLocal(cloudTex, clouds[i].x, clouds[i].y, clouds[i].w, clouds[i].h);
    }

    // Birds
    for (int i = 0; i < 3; i++) {
        if (birdTex) drawSpriteLocal(birdTex, birds[i].x, birds[i].y, birds[i].w, birds[i].h);
    }

    // Buildings behind walkway
    float buildingY = 203.0f;
    if (buildingTex) drawSpriteLocal(buildingTex, -3, buildingY-60, (float)SCENE_WIDTH+73.0f, 648.0f);

    // Road & walkway
    float walkwayHeight = 60.0f;
    float roadHeight = 200.0f;
    float roadY = walkwayHeight;

    if (walkwayTex) drawTiledSpriteLocal(walkwayTex, 0, 0, (float)SCENE_WIDTH, walkwayHeight, 15);       // bottom walkway
    if (roadTex) drawTiledSpriteLocal(roadTex, 0, roadY, (float)SCENE_WIDTH, roadHeight, 3);          // road

    // small border quad under top walkway
    glDisable(GL_TEXTURE_2D);
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
    glVertex2f(0, roadY + roadHeight);
    glVertex2f((float)SCENE_WIDTH, roadY + roadHeight);
    glVertex2f((float)SCENE_WIDTH, roadY + roadHeight + 8.0f);
    glVertex2f(0, roadY + roadHeight + 8.0f);
    glEnd();
    glEnable(GL_TEXTURE_2D);

    if (walkwayTex) drawTiledSpriteLocal(walkwayTex, 0, roadY + roadHeight + 8.0f, (float)SCENE_WIDTH, walkwayHeight - 32.0f, 15);

    // Bus station
    float busStationWidth  = 110.0f; // smaller bus station
    float busStationHeight = 60.0f;
    float busStationX = (float)SCENE_WIDTH - busStationWidth - 300.0f;
    float busStationY = roadY + roadHeight + 20.0f;
    if (busStationTex) drawSpriteLocal(busStationTex, busStationX, busStationY, busStationWidth, busStationHeight);

    // Crosswalk
    float crosswalkX = (float)SCENE_WIDTH / 2.0f - 25.0f;
    drawZebraCrossingLocal(roadY, roadHeight, crosswalkX, 17, 7, 5, 100, 40, 1.0f, 1.0f, 1.0f);

    // Pedestrian lights
    float bottomLightY = roadY - 10.0f;
    float topLightY = roadY + roadHeight + 10.0f;
    if (pedestrianLightTex) drawSpriteLocal(pedestrianLightTex, crosswalkX + 20.0f, topLightY, 20.0f, 30.0f); // top light

    // Vehicles
    drawVehiclesLocal();

    // bottom light & drawVehicles again? original code draws vehicles twice; keep single drawVehiclesLocal above
    if (pedestrianLightTex) drawSpriteLocal(pedestrianLightTex, crosswalkX - 10.0f, bottomLightY, 20.0f, 45.0f);

    glDisable(GL_TEXTURE_2D);
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    glutSwapBuffers();
}

/************************************************************
 * TIMER CALLBACK
 * - Called ~60 FPS
 * - Updates vehicle physics, jams, clouds, and birds
 * KEY SPEED CONTROLS:
 *  - clouds[i].x += 20.0f * dt   → cloud speed
 *  - birds[i].x  += 80.0f * dt   → bird speed
 *  - Vehicle::speed              → car speed
 ************************************************************/
void timerTraffic(int /*value*/) {
    float t = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;
    float dt = t - prevTime;
    prevTime = t;

    // --- Update vehicles physics and jams ---
    updateVehiclesLocal(dt);

    // --- Animate clouds ---
    for (int i = 0; i < 3; i++) {
        clouds[i].x += 20.0f * dt; // cloud speed (pixels/sec)
        if (clouds[i].x > SCENE_WIDTH) {
            clouds[i].x = -clouds[i].w; // respawn from left
        }
    }

    // --- Animate birds ---
    for (int i = 0; i < 3; i++) {
        birds[i].x += 80.0f * dt; // bird speed (faster than clouds)
        if (birds[i].x > SCENE_WIDTH) {
            birds[i].x = -birds[i].w; // respawn from left
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, timerTraffic, 0);
}

/************************************************************
 * RESHAPE (resizes projection when window resizes)
 ************************************************************/
void reshapeTraffic(int w, int h) {
    SCENE_WIDTH = w;
    SCENE_HEIGHT = h;
    glViewport(0, 0, w, h);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}



/************************************************************
 * INIT FUNCTION
 * - Loads all textures
 * - Seeds RNG
 * - Initializes vehicles, clouds, birds
 * - Starts GLUT timer
 ************************************************************/
void initTraffic() {
    // default window size
    SCENE_WIDTH = 1520;
    SCENE_HEIGHT = 920;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, SCENE_WIDTH, 0, SCENE_HEIGHT);
    glMatrixMode(GL_MODELVIEW);

    // load textures (use same asset paths as your original standalone)
    roadTex = loadTextureLocal("../assets/road2.png");
    walkwayTex = loadTextureLocal("../assets/walkway/walkway10.png");
    pedestrianLightTex = loadTextureLocal("../assets/crossRoad_light.png");
    busStationTex = loadTextureLocal("../assets/bus_station1.png");
    sunTex = loadTextureLocal("../assets/sun.png");
    cloudTex = loadTextureLocal("../assets/cloud1.png");
    birdTex = loadTextureLocal("../assets/bird.png");
    buildingTex = loadTextureLocal("../assets/building_view.png");

    vehicleTex[0] = loadTextureLocal("../assets/vehicles/4wheel.png");
    vehicleTex[1] = loadTextureLocal("../assets/vehicles/bus_model_1.png");
    vehicleTex[2] = loadTextureLocal("../assets/vehicles/rickshaw.png");
    vehicleTex[3] = loadTextureLocal("../assets/vehicles/van.png");
    vehicleTex[4] = loadTextureLocal("../assets/vehicles/brtc.png");
    vehicleTex[5] = loadTextureLocal("../assets/vehicles/suv.png");

    srand((unsigned int)time(0)); // seed randomness
    initVehiclesLocal();
    prevTime = glutGet(GLUT_ELAPSED_TIME) / 1000.0f;

    glutTimerFunc(0, timerTraffic, 0);
}

/************************************************************
 * AUDIO FUNCTIONS
 * - startTrafficAudio() : starts looping traffic.wav
 * - stopTrafficAudio()  : stops it
 * Modify:
 *  - Change audio file path
 *  - Adjust looping behavior
 ************************************************************/
void startTrafficAudio() {
    if (!audioInitialized) {
        gAudioEngine = new ma_engine();
        if (ma_engine_init(NULL, gAudioEngine) != MA_SUCCESS) {
            std::cerr << "Failed to init audio engine\n";
            return;
        }
        if (ma_sound_init_from_file(gAudioEngine, "../assets/traffic_sound.wav",
                                    MA_SOUND_FLAG_LOOPING, NULL, NULL, &trafficSound) != MA_SUCCESS) {
            std::cerr << "Failed to load traffic sound\n";
            return;
                                    }
        audioInitialized = true;
    }

    ma_sound_start(&trafficSound);
}

void stopTrafficAudio() {
    if (audioInitialized) {
        ma_sound_stop(&trafficSound);
    }
}
