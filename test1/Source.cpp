#define _CRT_SECURE_NO_WARNINGS 

#include <GL/freeglut.h> 

#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>
#include <vector>
#include <algorithm>
#include <iostream> 

#include <IL/il.h>   
#include <IL/ilu.h>  
#include <IL/ilut.h> 

#define PI 3.14159265358979323846f 
#define NUM_STARS 1500
#define NUM_ASTEROIDS 800

static float timeSpeed = 1.0f;
static float currentTime = 0.0f;

static int hoveredPlanetIndex = -1;

static float camDistance = 80.0f;
static float camAngleX = 25.0f;
static float camAngleY = -45.0f;

static int focusTarget = -1;
static float targetSmoothX = 0, targetSmoothY = 0, targetSmoothZ = 0;

static bool isPlanetSelectedView = false;
static float selectedViewCamDistance = 18.0f;
static float selectedViewCamAngleY = 0.0f;
static float selectedViewCamAngleX = 15.0f;

static int lastMouseX = 0, lastMouseY = 0;
static int mouseState = -1;
static int selectedPlanetIndex = -1;

static bool isPaused = false;
static bool showOrbits = true;
static bool showLabels = true;
static bool showGrid = false;

GLuint starsList;
GLuint orbitsList;
GLuint asteroidList;

GLuint planetTextures[9];
GLuint sunTexture;
bool texturesLoaded = false;
//1-------------------------------------------------------------------------------







struct CelestialBody {
    std::string name;
    float distance;
    float radius;
    float orbitSpeed;
    float rotationSpeed;
    float inclination;
    float r, g, b;
    int moonCount;
    bool hasRings;
    float ringInner, ringOuter;
    std::string info;

    float curX, curY, curZ;

    GLuint textureID;
};

bool loadPlanetTextures() {
    if (texturesLoaded) return true;

    const char* planetImageFiles[] = {
        "media/sun.jpg",
        "media/mercury.jpg",
        "media/venus.jpg",
        "media/earth.jpg",
        "media/mars.jpg",
        "media/jupiter.jpg",
        "media/saturn.jpg",
        "media/uranus.jpg",
        "media/neptune.jpg"
    };

    ilInit();
    iluInit();
    ilutInit();
    ilutRenderer(ILUT_OPENGL);

    glGenTextures(9, planetTextures);

    for (int i = 0; i < 9; i++) {
        ILuint imageID;
        ilGenImages(1, &imageID);
        ilBindImage(imageID);

        std::cout << "Loading texture: " << planetImageFiles[i] << std::endl;

        if (!ilLoadImage(planetImageFiles[i])) {
            std::cerr << "Failed to load image: " << planetImageFiles[i] << std::endl;
            std::cerr << "Error: " << iluErrorString(ilGetError()) << std::endl;
            ilDeleteImages(1, &imageID);
            continue;
        }

        if (!ilConvertImage(IL_RGBA, IL_UNSIGNED_BYTE)) {
            std::cerr << "Failed to convert image: " << planetImageFiles[i] << std::endl;
            ilDeleteImages(1, &imageID);
            continue;
        }

        glBindTexture(GL_TEXTURE_2D, planetTextures[i]);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);

        gluBuild2DMipmaps(GL_TEXTURE_2D, 4, ilGetInteger(IL_IMAGE_WIDTH),
            ilGetInteger(IL_IMAGE_HEIGHT), GL_RGBA,
            GL_UNSIGNED_BYTE, ilGetData());

        ilDeleteImages(1, &imageID);

        std::cout << "Successfully loaded: " << planetImageFiles[i] << std::endl;
    }

    sunTexture = planetTextures[0];

    texturesLoaded = true;
    std::cout << "All textures loaded successfully!" << std::endl;
    return true;
}

std::vector<CelestialBody> planets = {
    {"Mercury", 6.0f,  0.38f, 4.7f,  0.5f,  7.0f,  0.7f, 0.7f, 0.7f, 0, false, 0,0,
     "Mercury is the smallest planet in the Solar System and the closest to the Sun. It has no atmosphere to retain heat.", 0},

    {"Venus",   10.0f, 0.95f, 3.5f,  0.1f,  3.4f,  0.9f, 0.8f, 0.4f, 0, false, 0,0,
     "Venus is the second planet from the Sun. It is the hottest planet in our solar system due to its thick toxic atmosphere.", 0},

    {"Earth",   14.0f, 1.0f,  2.9f,  20.0f, 0.0f,  0.2f, 0.5f, 1.0f, 1, false, 0,0,
     "Earth is the third planet from the Sun and the only astronomical object known to harbor life.", 0},

    {"Mars",    20.0f, 0.53f, 2.4f,  19.0f, 1.85f, 1.0f, 0.4f, 0.2f, 2, false, 0,0,
     "Mars is a dusty, cold, desert world with a very thin atmosphere. It is also a dynamic planet with seasons.", 0},

    {"Jupiter", 35.0f, 2.8f,  1.3f,  45.0f, 1.3f,  0.9f, 0.7f, 0.5f, 79, false, 0,0,
     "Jupiter is the largest planet in the Solar System. It is a gas giant with a mass one-thousandth that of the Sun.", 0},

    {"Saturn",  48.0f, 2.4f,  0.9f,  42.0f, 2.5f,  0.9f, 0.8f, 0.6f, 82, true, 3.0f, 5.5f,
     "Saturn is the sixth planet from the Sun and the second-largest, famous for its complex ring system.", 0},

    {"Uranus",  62.0f, 1.6f,  0.6f,  30.0f, 0.8f,  0.5f, 0.8f, 0.9f, 27, true, 2.0f, 3.0f,
     "Uranus is an ice giant. It has the third-largest planetary radius and fourth-largest planetary mass in the Solar System.", 0},

    {"Neptune", 75.0f, 1.5f,  0.5f,  32.0f, 1.8f,  0.3f, 0.3f, 0.9f, 14, false, 0,0,
     "Neptune is the eighth and farthest-known Solar planet from the Sun. It is dark, cold, and whipped by supersonic winds.", 0}
};



//2------------------------------------------------------------------------------------------------------

void drawString(void* font, float x, float y, const char* str) {
    glRasterPos2f(x, y);
    for (const char* c = str; *c != '\0'; ++c) {
        glutBitmapCharacter(font, *c);
    }
}



void initStars() {
    starsList = glGenLists(1);
    glNewList(starsList, GL_COMPILE);
    glDisable(GL_LIGHTING);
    glBegin(GL_POINTS);

    for (int i = 0; i < NUM_STARS; ++i) {
        float theta = (float)(rand() % 360) * PI / 180.0f;
        float phi = (float)(rand() % 180) * PI / 180.0f;
        float dist = 300.0f + (rand() % 200);

        float x = dist * sinf(phi) * cosf(theta);
        float y = dist * sinf(phi) * sinf(theta);
        float z = dist * cosf(phi);

        float b = 0.5f + ((rand() % 100) / 200.0f);
        glColor3f(b, b, b);


        glVertex3f(x, y, z);
    }

    glEnd();
    glEnable(GL_LIGHTING);
    glEndList();
}



void initAsteroids() {
    asteroidList = glGenLists(1);
    glNewList(asteroidList, GL_COMPILE);
    glDisable(GL_LIGHTING);
    glPointSize(1.5f);
    glBegin(GL_POINTS);
    for (int i = 0; i < NUM_ASTEROIDS; i++) {
        float angle = (float)(rand() % 360) * PI / 180.0f;
        float dist = 26.0f + ((rand() % 40) / 10.0f);
        float height = ((rand() % 20) / 10.0f) - 1.0f;
        float r = 0.6f + ((rand() % 20) / 100.0f);
        glColor3f(r, r * 0.9f, r * 0.8f);
        glVertex3f(dist * cosf(angle), height, dist * sinf(angle));
    }
    glEnd();
    glEnable(GL_LIGHTING);
    glEndList();
}



void initOrbits() {
    orbitsList = glGenLists(1);
    glNewList(orbitsList, GL_COMPILE);
    glDisable(GL_LIGHTING);
    glLineWidth(1.0f);
    for (const auto& p : planets) {
        glBegin(GL_LINE_LOOP);
        glColor4f(p.r * 0.5f, p.g * 0.5f, p.b * 0.5f, 0.4f);
        for (int i = 0; i < 360; ++i) {
            float rad = (float)i * PI / 180.0f;
            float x = p.distance * cosf(rad);
            float z = p.distance * sinf(rad);
            float y = z * sinf(p.inclination * PI / 180.0f);
            z = z * cosf(p.inclination * PI / 180.0f);
            glVertex3f(x, y, z);
        }
        glEnd();
    }
    glEnable(GL_LIGHTING);
    glEndList();
}



void init() {
    glClearColor(0.01f, 0.01f, 0.03f, 1.0f);
    glEnable(GL_DEPTH_TEST);

    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_COLOR_MATERIAL);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);

    glEnable(GL_TEXTURE_2D);

    GLfloat ambient[] = { 0.05f, 0.05f, 0.05f, 1.0f };
    GLfloat diffuse[] = { 1.0f, 0.95f, 0.9f, 1.0f };
    GLfloat specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glLightfv(GL_LIGHT0, GL_AMBIENT, ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, specular);
    glLightfv(GL_LIGHT0, GL_POSITION, new float[4] {0.0f, 0.0f, 0.0f, 1.0f});

    initStars();
    initAsteroids();
    initOrbits();

    if (loadPlanetTextures()) {
        for (int i = 0; i < (int)planets.size(); i++) {
            planets[i].textureID = planetTextures[i + 1];
        }
    }

    srand((unsigned int)time(NULL));
}
//3-----------------------------------------------------------------------

void drawSun() {
    glPushMatrix();

    if (texturesLoaded && sunTexture != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, sunTexture);

        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);

        GLfloat matColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat matSpecular[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat matShininess[] = { 100.0f };
        GLfloat matEmission[] = { 0.3f, 0.2f, 0.0f, 1.0f };

        glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, matColor);
        glMaterialfv(GL_FRONT, GL_SPECULAR, matSpecular);
        glMaterialfv(GL_FRONT, GL_SHININESS, matShininess);
        glMaterialfv(GL_FRONT, GL_EMISSION, matEmission);

        glColor3f(1.0f, 1.0f, 1.0f);

        GLUquadricObj* sunSphere = gluNewQuadric();
        gluQuadricTexture(sunSphere, GL_TRUE);
        gluQuadricNormals(sunSphere, GLU_SMOOTH);

        glRotatef(currentTime * 5.0f, 0.0f, 1.0f, 0.0f);

        gluSphere(sunSphere, 3.5f, 50, 50);

        gluDeleteQuadric(sunSphere);

        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);

        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        for (int i = 1; i <= 6; i++) {
            glColor4f(1.0f, 0.6f, 0.1f, 0.25f - (i * 0.04f));
            glutSolidSphere(3.5f + (i * 0.4f), 40, 40);
        }

        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);

        glMaterialfv(GL_FRONT, GL_EMISSION, new float[4] {0, 0, 0, 1});
    }
    else {
        glDisable(GL_LIGHTING);
        glColor3f(1.0f, 0.8f, 0.2f);
        glutSolidSphere(3.5f, 50, 50);

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        for (int i = 1; i <= 6; i++) {
            glColor4f(1.0f, 0.6f, 0.1f, 0.25f - (i * 0.04f));
            glutSolidSphere(3.5f + (i * 0.4f), 40, 40);
        }
        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);

        GLfloat emission[] = { 1.0f, 0.5f, 0.0f, 1.0f };
        glMaterialfv(GL_FRONT, GL_EMISSION, emission);
        glutSolidSphere(3.5f, 50, 50);
        glMaterialfv(GL_FRONT, GL_EMISSION, new float[4] {0, 0, 0, 1});
    }

    glPopMatrix();
}

void drawRing(float inner, float outer) {
    glDisable(GL_LIGHTING);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.8f, 0.75f, 0.6f, 0.7f);
    glPushMatrix();
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    GLUquadricObj* disk = gluNewQuadric();
    gluDisk(disk, inner, outer, 60, 1);
    gluDeleteQuadric(disk);
    glPopMatrix();
    glDisable(GL_BLEND);
    glEnable(GL_LIGHTING);
}

void drawTexturedPlanet(const CelestialBody& p) {
    glPushMatrix();

    if (texturesLoaded && p.textureID != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, p.textureID);

        GLfloat matColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat matSpecular[] = { 0.5f, 0.5f, 0.5f, 1.0f };
        GLfloat matShininess[] = { 50.0f };

        glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, matColor);
        glMaterialfv(GL_FRONT, GL_SPECULAR, matSpecular);
        glMaterialfv(GL_FRONT, GL_SHININESS, matShininess);

        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glDisable(GL_TEXTURE_2D);
        glColor3f(p.r, p.g, p.b);
        GLfloat matColor[] = { p.r, p.g, p.b, 1.0f };
        glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, matColor);
    }

    GLUquadricObj* sphere = gluNewQuadric();
    gluQuadricTexture(sphere, GL_TRUE);
    gluQuadricNormals(sphere, GLU_SMOOTH);

    gluSphere(sphere, p.radius, 30, 30);

    gluDeleteQuadric(sphere);

    glDisable(GL_TEXTURE_2D);

    glPopMatrix();
}

void drawPlanets() {
    int idx = 0;
    for (auto& p : planets) {
        glPushMatrix();
        float angle = currentTime * p.orbitSpeed * 0.1f;
        float x = p.distance * cosf(angle);
        float z = p.distance * sinf(angle);
        float y = z * sinf(p.inclination * PI / 180.0f);
        z = z * cosf(p.inclination * PI / 180.0f);

        p.curX = x; p.curY = y; p.curZ = z;

        glTranslatef(x, y, z);

        if (showLabels && selectedPlanetIndex != idx && focusTarget != idx && !isPlanetSelectedView) {
            glDisable(GL_LIGHTING);
            glDisable(GL_TEXTURE_2D);
            glColor3f(1, 1, 1);
            glRasterPos3f(0.0f, p.radius + 1.5f, 0.0f);
            for (char c : p.name) glutBitmapCharacter(GLUT_BITMAP_HELVETICA_12, c);
            glEnable(GL_LIGHTING);
        }

        glRotatef(currentTime * p.rotationSpeed, 0.0f, 1.0f, 0.0f);

        drawTexturedPlanet(p);

        if (p.hasRings) drawRing(p.ringInner, p.ringOuter);

        if (p.moonCount > 0) {
            glPushMatrix();
            glRotatef(currentTime * 80.0f, 0.0f, 1.0f, 0.0f);
            glTranslatef(p.radius + 1.0f, 0.0f, 0.0f);
            glDisable(GL_TEXTURE_2D);
            glColor3f(0.6f, 0.6f, 0.6f);
            glutSolidSphere(p.radius * 0.25f, 10, 10);
            glPopMatrix();
        }
        glPopMatrix();
        idx++;
    }
}

//4--------------------------------------------------------------------

void checkPlanetHover(int x, int y) {
    if (isPlanetSelectedView) return;

    GLint viewport[4];
    GLdouble modelview[16];
    GLdouble projection[16];
    GLdouble winX, winY, winZ;

    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);

    float mouseX = (float)x;
    float mouseY = (float)viewport[3] - (float)y;

    int newHoveredIndex = -1;

    for (int i = 0; i < (int)planets.size(); ++i) {
        gluProject(planets[i].curX, planets[i].curY, planets[i].curZ,
            modelview, projection, viewport,
            &winX, &winY, &winZ);

        float dist = (float)sqrt(pow(mouseX - winX, 2) + pow(mouseY - winY, 2));

        if (dist < 20.0f) {
            newHoveredIndex = i;
            break;
        }
    }

    if (newHoveredIndex != hoveredPlanetIndex) {
        hoveredPlanetIndex = newHoveredIndex;
        glutPostRedisplay();
    }
}



void drawHoverPopup() {
    if (hoveredPlanetIndex == -1) return;
    if (selectedPlanetIndex != -1) return;
    if (isPlanetSelectedView) return;

    GLint viewport[4];
    GLdouble modelview[16], projection[16];
    GLdouble winX, winY, winZ;

    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);

    CelestialBody& p = planets[hoveredPlanetIndex];

    gluProject(p.curX, p.curY, p.curZ,
        modelview, projection, viewport,
        &winX, &winY, &winZ);

    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    int boxW = 100;
    int boxH = 60;
    int xPos = (int)winX + 25;
    int yPos = (int)winY - boxH / 2;

    if (xPos + boxW > w) xPos = (int)winX - boxW - 25;
    if (yPos + boxH > h) yPos = h - boxH;
    if (yPos < 0) yPos = 0;

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.05f, 0.05f, 0.1f, 0.7f);

    glBegin(GL_QUADS);
    glVertex2f((float)xPos, (float)yPos);
    glVertex2f((float)(xPos + boxW), (float)yPos);
    glVertex2f((float)(xPos + boxW), (float)(yPos + boxH));
    glVertex2f((float)xPos, (float)(yPos + boxH));
    glEnd();

    void* fontText = GLUT_BITMAP_HELVETICA_10;
    int textX = xPos + 10;
    int textY = yPos + boxH - 15;

    glColor3f(1.0f, 1.0f, 1.0f);
    char buffer[100];

    sprintf(buffer, "Size: %.2f", p.radius);
    drawString(fontText, (float)textX, (float)textY, buffer);
    textY -= 15;

    sprintf(buffer, "Dist: %.1f", p.distance);
    drawString(fontText, (float)textX, (float)textY, buffer);
    textY -= 15;

    sprintf(buffer, "Moons: %d", p.moonCount);
    drawString(fontText, (float)textX, (float)textY, buffer);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void drawSelectedPlanetView() {
    if (selectedPlanetIndex == -1) return;

    CelestialBody& p = planets[selectedPlanetIndex];

    if (texturesLoaded && p.textureID != 0) {
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, p.textureID);

        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);

        GLfloat matColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
        GLfloat matSpecular[] = { 0.5f, 0.5f, 0.5f, 1.0f };
        GLfloat matShininess[] = { 50.0f };

        glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, matColor);
        glMaterialfv(GL_FRONT, GL_SPECULAR, matSpecular);
        glMaterialfv(GL_FRONT, GL_SHININESS, matShininess);
        glMaterialfv(GL_FRONT, GL_EMISSION, new float[4] {0, 0, 0, 1});

        glColor3f(1.0f, 1.0f, 1.0f);
    }
    else {
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_LIGHTING);
        glEnable(GL_LIGHT0);
        glColor3f(p.r, p.g, p.b);
        GLfloat matColor[] = { p.r, p.g, p.b, 1.0f };
        glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, matColor);
    }

    glPushMatrix();

    glRotatef(selectedViewCamAngleY, 0.0f, 1.0f, 0.0f);
    glRotatef(selectedViewCamAngleX, 1.0f, 0.0f, 0.0f);

    glTranslatef(0.0f, 8.0f, 0.0f);

    glRotatef(currentTime * p.rotationSpeed * 8.0f, 0.0f, 1.0f, 0.0f);

    const float FIXED_PLANET_SIZE = 1.5f;

    GLUquadricObj* sphere = gluNewQuadric();
    gluQuadricTexture(sphere, GL_TRUE);
    gluQuadricNormals(sphere, GLU_SMOOTH);

    gluSphere(sphere, FIXED_PLANET_SIZE, 50, 50);

    gluDeleteQuadric(sphere);

    if (p.hasRings) {
        glPushMatrix();
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
        glRotatef(currentTime * 15.0f, 0.0f, 0.0f, 1.0f);

        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.8f, 0.75f, 0.6f, 0.7f);

        GLUquadricObj* disk = gluNewQuadric();
        gluDisk(disk, p.ringInner, p.ringOuter, 60, 1);
        gluDeleteQuadric(disk);

        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
        glPopMatrix();
    }

    glPopMatrix();

    glDisable(GL_TEXTURE_2D);
}



//5----------------------------------------------------

void drawInfoPopupSelectedView() {
    if (selectedPlanetIndex == -1) return;

    CelestialBody& p = planets[selectedPlanetIndex];
    int w = glutGet(GLUT_WINDOW_WIDTH);
    int h = glutGet(GLUT_WINDOW_HEIGHT);

    int boxHeight = 250;
    int boxWidth = 450;
    int boxX = (w - boxWidth) / 2;
    int boxY = 40;

    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h);

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.05f, 0.05f, 0.1f, 0.9f);

    glBegin(GL_QUADS);
    glVertex2f((float)boxX, (float)boxY);
    glVertex2f((float)(boxX + boxWidth), (float)boxY);
    glVertex2f((float)(boxX + boxWidth), (float)(boxY + boxHeight));
    glVertex2f((float)boxX, (float)(boxY + boxHeight));
    glEnd();

    glColor3f(0.5f, 0.8f, 1.0f);
    glLineWidth(2.0f);

    glBegin(GL_LINE_LOOP);
    glVertex2f((float)boxX, (float)boxY);
    glVertex2f((float)(boxX + boxWidth), (float)boxY);
    glVertex2f((float)(boxX + boxWidth), (float)(boxY + boxHeight));
    glVertex2f((float)boxX, (float)(boxY + boxHeight));
    glEnd();

    glLineWidth(1.0f);

    glColor3f(1.0f, 1.0f, 0.0f);
    void* fontTitle = GLUT_BITMAP_HELVETICA_18;
    drawString(fontTitle, (float)(boxX + 20), (float)(boxY + boxHeight - 30), ("Planet: " + p.name).c_str());

    glColor3f(0.9f, 0.9f, 1.0f);
    void* fontText = GLUT_BITMAP_HELVETICA_12;

    int textY = boxY + boxHeight - 70;
    int textX1 = boxX + 20;
    int textX2 = boxX + boxWidth / 2 + 20;

    std::string desc = p.info;
    int charCount = 0;
    std::string line = "";

    for (char c : desc) {
        line += c;
        charCount++;
        if (charCount > 55 && c == ' ') {
            drawString(fontText, (float)textX1, (float)textY, line.c_str());
            line = "";
            charCount = 0;
            textY -= 18;
        }
    }
    if (!line.empty()) {
        drawString(fontText, (float)textX1, (float)textY, line.c_str());
        textY -= 25;
    }

    glColor3f(0.3f, 0.5f, 0.8f);
    glBegin(GL_LINES);
    glVertex2f((float)(boxX + 20), (float)textY);
    glVertex2f((float)(boxX + boxWidth - 20), (float)textY);
    glEnd();

    textY -= 20;

    glColor3f(1.0f, 1.0f, 1.0f);
    char buffer[100];

    int col1Y = textY;

    sprintf(buffer, "Distance: %.1f units", p.distance);
    drawString(fontText, (float)textX1, (float)col1Y, buffer);
    col1Y -= 20;

    sprintf(buffer, "Radius: %.2f units", p.radius);
    drawString(fontText, (float)textX1, (float)col1Y, buffer);
    col1Y -= 20;

    sprintf(buffer, "Orbit Speed: %.1f", p.orbitSpeed);
    drawString(fontText, (float)textX1, (float)col1Y, buffer);
    col1Y -= 20;

    sprintf(buffer, "Rotation: %.1f", p.rotationSpeed);
    drawString(fontText, (float)textX1, (float)col1Y, buffer);

    int col2Y = textY;

    sprintf(buffer, "Inclination: %.1f°", p.inclination);
    drawString(fontText, (float)textX2, (float)col2Y, buffer);
    col2Y -= 20;

    sprintf(buffer, "Moons: %d", p.moonCount);
    drawString(fontText, (float)textX2, (float)col2Y, buffer);
    col2Y -= 20;

    sprintf(buffer, "Rings: %s", p.hasRings ? "Yes" : "No");
    drawString(fontText, (float)textX2, (float)col2Y, buffer);
    col2Y -= 60;

    glColor3f(0.7f, 0.7f, 0.7f);
    drawString(fontText, (float)(w / 2 - 100), (float)col2Y,
        "[Click anywhere or press ESC to exit]");

    glDisable(GL_BLEND);

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}

void checkPlanetClick(int x, int y) {
    if (isPlanetSelectedView) {
        selectedPlanetIndex = -1;
        isPlanetSelectedView = false;
        isPaused = false;

        selectedViewCamDistance = 18.0f;
        selectedViewCamAngleY = 0.0f;
        selectedViewCamAngleX = 15.0f;

        glutPostRedisplay();
        return;
    }

    GLint viewport[4];
    GLdouble modelview[16];
    GLdouble projection[16];
    GLdouble winX, winY, winZ;

    glGetIntegerv(GL_VIEWPORT, viewport);
    glGetDoublev(GL_MODELVIEW_MATRIX, modelview);
    glGetDoublev(GL_PROJECTION_MATRIX, projection);

    float mouseX = (float)x;
    float mouseY = (float)viewport[3] - (float)y;

    selectedPlanetIndex = -1;

    for (int i = 0; i < (int)planets.size(); ++i) {
        gluProject(planets[i].curX, planets[i].curY, planets[i].curZ,
            modelview, projection, viewport,
            &winX, &winY, &winZ);

        float dist = (float)sqrt(pow(mouseX - winX, 2) + pow(mouseY - winY, 2));

        if (dist < 25.0f) {
            selectedPlanetIndex = i;
            isPlanetSelectedView = true;
            isPaused = true;

            selectedViewCamDistance = 18.0f;
            selectedViewCamAngleY = 0.0f;
            selectedViewCamAngleX = 15.0f;

            break;
        }
    }

    glutPostRedisplay();
}

void drawHUD() {
    if (isPlanetSelectedView) return;

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT));

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glColor3f(1, 1, 1);
    int h = glutGet(GLUT_WINDOW_HEIGHT);

    drawString(GLUT_BITMAP_HELVETICA_18, 20.0f, (float)(h - 30), "Solar System Interactive");

    std::string status = "Status: " + std::string(isPaused ? "PAUSED" : "RUNNING");
    drawString(GLUT_BITMAP_HELVETICA_12, 20.0f, (float)(h - 50), status.c_str());

    drawString(GLUT_BITMAP_HELVETICA_12, 20.0f, (float)(h - 70), "Click on a planet for info!");

    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);

    glEnable(GL_LIGHTING);
}

//6-------------------------------------------------------------------------------
void display() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    if (isPlanetSelectedView && selectedPlanetIndex != -1) {
        glLoadIdentity();

        float eyeDist = selectedViewCamDistance;

        float eyeX = 0.0f;
        float eyeY = selectedViewCamDistance * 0.3f;
        float eyeZ = selectedViewCamDistance;

        float radY = selectedViewCamAngleY * PI / 180.0f;
        float radX = selectedViewCamAngleX * PI / 180.0f;

        eyeX = eyeDist * sinf(radY) * cosf(radX);
        eyeZ = eyeDist * cosf(radY) * cosf(radX);
        eyeY = eyeDist * sinf(radX);

        float lookY = 5.0f;

        gluLookAt(eyeX, eyeY, eyeZ,
            0.0f, lookY, 0.0f,
            0.0f, 1.0f, 0.0f);

        glDisable(GL_LIGHTING);
        glDisable(GL_TEXTURE_2D);
        glCallList(starsList);
        glEnable(GL_LIGHTING);

        drawSelectedPlanetView();

        drawInfoPopupSelectedView();
    }
    else {
        glLoadIdentity();

        float ex, ey, ez, cx, cy, cz;

        if (focusTarget == -1) {
            float radX = camAngleX * PI / 180.0f;
            float radY = camAngleY * PI / 180.0f;
            ey = camDistance * sinf(radX);
            float proj = camDistance * cosf(radX);
            ex = proj * sinf(radY);
            ez = proj * cosf(radY);
            cx = 0; cy = 0; cz = 0;
        }
        else {
            CelestialBody& p = planets[focusTarget];
            targetSmoothX += (p.curX - targetSmoothX) * 0.1f;
            targetSmoothY += (p.curY - targetSmoothY) * 0.1f;
            targetSmoothZ += (p.curZ - targetSmoothZ) * 0.1f;

            cx = targetSmoothX; cy = targetSmoothY; cz = targetSmoothZ;
            float offset = p.radius * 6.0f + 10.0f;
            ex = cx + offset * sinf(camAngleY * PI / 180.0f);
            ez = cz + offset * cosf(camAngleY * PI / 180.0f);
            ey = cy + offset * 0.5f;
        }

        gluLookAt(ex, ey, ez, cx, cy, cz, 0.0f, 1.0f, 0.0f);

        glDisable(GL_TEXTURE_2D);
        glCallList(starsList);
        if (showOrbits) glCallList(orbitsList);

        glPushMatrix();
        glRotatef(currentTime * 0.5f, 0.0f, 1.0f, 0.0f);
        glCallList(asteroidList);
        glPopMatrix();

        if (showGrid && focusTarget == -1) {
            glDisable(GL_LIGHTING);
            glDisable(GL_TEXTURE_2D);
            glColor3f(0.2f, 0.2f, 0.2f);
            glBegin(GL_LINES);
            for (int i = -100; i <= 100; i += 10) {
                glVertex3f((float)i, 0.0f, -100.0f); glVertex3f((float)i, 0.0f, 100.0f);
                glVertex3f(-100.0f, 0.0f, (float)i); glVertex3f(100.0f, 0.0f, (float)i);
            }
            glEnd();
            glEnable(GL_LIGHTING);
        }

        drawSun();
        drawPlanets();
        drawHUD();
        drawHoverPopup();
    }

    glutSwapBuffers();
}

void idle() {
    if (!isPaused) {
        currentTime += 0.01f * timeSpeed;
    }
    glutPostRedisplay();
}

void mouse(int button, int state, int x, int y) {
    if (button == 3) {
        if (isPlanetSelectedView) {
            selectedViewCamDistance -= 2.0f;
            if (selectedViewCamDistance < 10) selectedViewCamDistance = 10;
        }
        else {
            camDistance -= 5.0f; if (camDistance < 10) camDistance = 10;
        }
    }
    else if (button == 4) {
        if (isPlanetSelectedView) {
            selectedViewCamDistance += 2.0f;
            if (selectedViewCamDistance > 50) selectedViewCamDistance = 50;
        }
        else {
            camDistance += 5.0f; if (camDistance > 300) camDistance = 300;
        }
    }

    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        mouseState = GLUT_LEFT_BUTTON;
        lastMouseX = x; lastMouseY = y;

        checkPlanetClick(x, y);
    }
    else if (state == GLUT_UP) {
        mouseState = -1;
    }

    glutPostRedisplay();
}


void motion(int x, int y) {
    if (mouseState == GLUT_LEFT_BUTTON) {
        if (isPlanetSelectedView && selectedPlanetIndex != -1) {
            selectedViewCamAngleY += (x - lastMouseX) * 0.5f;
            selectedViewCamAngleX += (y - lastMouseY) * 0.3f;

            if (selectedViewCamAngleX > 80.0f) selectedViewCamAngleX = 80.0f;
            if (selectedViewCamAngleX < -80.0f) selectedViewCamAngleX = -80.0f;
        }
        else if (selectedPlanetIndex == -1) {
            camAngleY += (x - lastMouseX) * 0.5f;
            camAngleX += (y - lastMouseY) * 0.5f;

            if (camAngleX > 89) camAngleX = 89;
            if (camAngleX < -89) camAngleX = -89;
        }

        lastMouseX = x; lastMouseY = y;
        glutPostRedisplay();
    }
}
//7-----------------------------------------------------


void keyboard(unsigned char key, int x, int y) {
    switch (key) {
    case 27:
        if (isPlanetSelectedView) {
            selectedPlanetIndex = -1;
            isPlanetSelectedView = false;
            isPaused = false;

            selectedViewCamDistance = 18.0f;
            selectedViewCamAngleY = 0.0f;
            selectedViewCamAngleX = 15.0f;

            glutPostRedisplay();
        }
        else {
            exit(0);
        }
        break;
    case ' ':
        if (!isPlanetSelectedView) {
            isPaused = !isPaused;
        }
        break;
    case 'f': case 'F':
        if (!isPlanetSelectedView) {
            focusTarget++;
            if (focusTarget >= (int)planets.size()) focusTarget = -1;
        }
        break;
    case 'o': case 'O': showOrbits = !showOrbits; break;
    case 'l': case 'L': showLabels = !showLabels; break;
    case 'g': case 'G': showGrid = !showGrid; break;
    case '+': case '=': timeSpeed *= 1.2f; break;
    case '-': case '_': timeSpeed /= 1.2f; break;
    }
    glutPostRedisplay();
}

void special(int key, int x, int y) {
    switch (key) {
    case GLUT_KEY_LEFT: camAngleY -= 5.0f; break;
    case GLUT_KEY_RIGHT: camAngleY += 5.0f; break;
    case GLUT_KEY_UP: camAngleX += 5.0f; if (camAngleX > 89) camAngleX = 89; break;
    case GLUT_KEY_DOWN: camAngleX -= 5.0f; if (camAngleX < -89) camAngleX = -89; break;
    }
    glutPostRedisplay();
}

void reshape(int w, int h) {
    if (h == 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(45.0f, (float)w / h, 1.0f, 1000.0f);
    glMatrixMode(GL_MODELVIEW);
}
//8-------------------------------------------------------------------

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);

    glutInitWindowSize(1280, 720);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("Solar System Simulator with Realistic Textures");

    init();
    glutDisplayFunc(display);
    glutIdleFunc(idle);
    glutReshapeFunc(reshape);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(special);
    glutMouseFunc(mouse);
    glutMotionFunc(motion);
    glutPassiveMotionFunc(checkPlanetHover);

    glutMainLoop();
    return 0;
}
//9-------------------------------------------------------