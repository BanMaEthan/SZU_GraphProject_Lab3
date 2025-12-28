#define GL_GLEXT_PROTOTYPES
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/glx.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <map>
#include <chrono>
#include "math/MathUtils.h"
#include "game/IKSolver.h"
#include "proc/ProceduralMesh.h"
#include "proc/ProceduralSky.h"
#include <cmath>
#include <random>

// #define STB_IMAGE_IMPLEMENTATION
// #include "stb_image.h"

// --- Texture Helper ---
GLuint LoadTexture2D(const char* path) {
    // Fallback to procedural texture since stb_image.h seems truncated/missing implementation
    std::cout << "Fake-Loading texture: " << path << "\n";
    
    int w = 64, h = 64;
    std::vector<unsigned char> data(w * h * 3);
    
    // Generate simple pattern based on path hash or just checkerboard
    bool isBee = std::string(path).find("bee.png") != std::string::npos;
    bool isNectar = std::string(path).find("bee_nectar.png") != std::string::npos;
    
    for(int y=0; y<h; ++y) {
        for(int x=0; x<w; ++x) {
            int i = (y*w + x)*3;
            bool check = ((x/8) + (y/8)) % 2 == 0;
            
            if(isBee) {
                // Yellow/Black stripes
                if(y % 16 < 8) { data[i]=255; data[i+1]=255; data[i+2]=0; } // Yellow
                else { data[i]=20; data[i+1]=20; data[i+2]=20; } // Black
            } else if(isNectar) {
                // Yellow/Red stripes?
                if(y % 16 < 8) { data[i]=255; data[i+1]=255; data[i+2]=0; } // Yellow
                else { data[i]=255; data[i+1]=50; data[i+2]=50; } // Reddish
            } else {
                // Checkerboard
                if(check) { data[i]=255; data[i+1]=255; data[i+2]=255; }
                else { data[i]=200; data[i+1]=100; data[i+2]=100; }
            }
        }
    }

    GLuint tex; 
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w, h, 0, GL_RGB, GL_UNSIGNED_BYTE, data.data());
    
    // Minecraft style settings
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    
    return tex;
}

// --- Bee Structure ---
struct Bee {
    // Bee is logically at the center of the screen (0,y,0) in view space, 
    // but its "World Position" is tracked by offsetX/offsetZ.
    // So we don't store world x/z here, we rely on the global offsetX/offsetZ.
    // We only store local height and orientation.
    float heightOffset = 0.0f; // Height above terrain
    float yaw = 0.0f;
    float pitch = 0.0f;
    
    bool hasNectar = false;
    float nectarTimer = 0.0f;
    
    GLuint texNormal = 0;
    GLuint texNectar = 0;
    
    // Draw Bee (Simple Box Mapping for now)
    void draw() {
        GLuint tex = hasNectar ? texNectar : texNormal;
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex);
        glColor3f(1,1,1); // White to modulate texture
        
        glPushMatrix();
        // Bee body (Cube)
        float s = 0.4f; // Size
        glScalef(s, s, s*1.5f); // Elongated body
        
        // Simple Cube with UVs
        glBegin(GL_QUADS);
        // Front
        glNormal3f(0,0,1); glTexCoord2f(0,0); glVertex3f(-1,-1,1);
        glNormal3f(0,0,1); glTexCoord2f(1,0); glVertex3f( 1,-1,1);
        glNormal3f(0,0,1); glTexCoord2f(1,1); glVertex3f( 1, 1,1);
        glNormal3f(0,0,1); glTexCoord2f(0,1); glVertex3f(-1, 1,1);
        // Back
        glNormal3f(0,0,-1); glTexCoord2f(0,0); glVertex3f( 1,-1,-1);
        glNormal3f(0,0,-1); glTexCoord2f(1,0); glVertex3f(-1,-1,-1);
        glNormal3f(0,0,-1); glTexCoord2f(1,1); glVertex3f(-1, 1,-1);
        glNormal3f(0,0,-1); glTexCoord2f(0,1); glVertex3f( 1, 1,-1);
        // Top
        glNormal3f(0,1,0); glTexCoord2f(0,0); glVertex3f(-1, 1, 1);
        glNormal3f(0,1,0); glTexCoord2f(1,0); glVertex3f( 1, 1, 1);
        glNormal3f(0,1,0); glTexCoord2f(1,1); glVertex3f( 1, 1,-1);
        glNormal3f(0,1,0); glTexCoord2f(0,1); glVertex3f(-1, 1,-1);
        // Bottom
        glNormal3f(0,-1,0); glTexCoord2f(0,0); glVertex3f(-1,-1,-1);
        glNormal3f(0,-1,0); glTexCoord2f(1,0); glVertex3f( 1,-1,-1);
        glNormal3f(0,-1,0); glTexCoord2f(1,1); glVertex3f( 1,-1, 1);
        glNormal3f(0,-1,0); glTexCoord2f(0,1); glVertex3f(-1,-1, 1);
        // Right
        glNormal3f(1,0,0); glTexCoord2f(0,0); glVertex3f( 1,-1, 1);
        glNormal3f(1,0,0); glTexCoord2f(1,0); glVertex3f( 1,-1,-1);
        glNormal3f(1,0,0); glTexCoord2f(1,1); glVertex3f( 1, 1,-1);
        glNormal3f(1,0,0); glTexCoord2f(0,1); glVertex3f( 1, 1, 1);
        // Left
        glNormal3f(-1,0,0); glTexCoord2f(0,0); glVertex3f(-1,-1,-1);
        glNormal3f(-1,0,0); glTexCoord2f(1,0); glVertex3f(-1,-1, 1);
        glNormal3f(-1,0,0); glTexCoord2f(1,1); glVertex3f(-1, 1, 1);
        glNormal3f(-1,0,0); glTexCoord2f(0,1); glVertex3f(-1, 1,-1);
        glEnd();
        
        glPopMatrix();
        glDisable(GL_TEXTURE_2D);
    }
};

enum CameraMode { FIRST_PERSON, THIRD_PERSON };

// --- Shader Helpers & Sources ---
static void checkShaderError(GLuint shader, const char* name) {
    GLint success; glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if(!success){
        char log[1024]; glGetShaderInfoLog(shader, 1024, nullptr, log);
        std::cerr << "Shader Error (" << name << "): " << log << "\n";
    }
}
static void checkProgramError(GLuint prog, const char* name) {
    GLint success; glGetProgramiv(prog, GL_LINK_STATUS, &success);
    if(!success){
        char log[1024]; glGetProgramInfoLog(prog, 1024, nullptr, log);
        std::cerr << "Program Error (" << name << "): " << log << "\n";
    }
}

const char* terrainVS = R"(
#version 120
uniform float offsetX;
uniform float offsetZ;
uniform float amp;
uniform float freq;
uniform vec3 lightDir; // Direction TO light

varying vec3 vNormal;
varying vec3 vWorldPos;
varying float vHeight;

// Simplex Noise 2D (Ashima Arts)
vec3 permute(vec3 x) { return mod(((x*34.0)+1.0)*x, 289.0); }
float snoise(vec2 v){
  const vec4 C = vec4(0.211324865405187, 0.366025403784439,
           -0.577350269189626, 0.024390243902439);
  vec2 i  = floor(v + dot(v, C.yy) );
  vec2 x0 = v -   i + dot(i, C.xx);
  vec2 i1;
  i1 = (x0.x > x0.y) ? vec2(1.0, 0.0) : vec2(0.0, 1.0);
  vec4 x12 = x0.xyxy + C.xxzz;
  x12.xy -= i1;
  i = mod(i, 289.0);
  vec3 p = permute( permute( i.y + vec3(0.0, i1.y, 1.0 ))
  + i.x + vec3(0.0, i1.x, 1.0 ));
  vec3 m = max(0.5 - vec3(dot(x0,x0), dot(x12.xy,x12.xy), dot(x12.zw,x12.zw)), 0.0);
  m = m*m ;
  m = m*m ;
  vec3 x = 2.0 * fract(p * C.www) - 1.0;
  vec3 h = abs(x) - 0.5;
  vec3 ox = floor(x + 0.5);
  vec3 a0 = x - ox;
  m *= 1.79284291400159 - 0.85373472095314 * ( a0*a0 + h*h );
  vec3 g;
  g.x  = a0.x  * x0.x  + h.x  * x0.y;
  g.yz = a0.yz * x12.xz + h.yz * x12.yw;
  return 130.0 * dot(m, g);
}

float getHeight(float x, float z) {
    // Mimic the CPU logic: amp * noise(freq*x, freq*z)
    // Note: CPU uses Perlin2D (0..1 usually? or -1..1?)
    // snoise is -1..1.
    // We might need to adjust range if CPU Perlin is 0..1
    return amp * snoise(vec2(x * freq, z * freq));
}

void main() {
    vec4 pos = gl_Vertex;
    float x = pos.x + offsetX;
    float z = pos.z + offsetZ;
    
    // Displace
    float h = getHeight(x, z);
    pos.y = h;
    vHeight = h;
    vWorldPos = pos.xyz;
    
    // Calculate Normal using Finite Difference
    float d = 0.1;
    float hx = getHeight(x + d, z);
    float hz = getHeight(x, z + d);
    
    vec3 v1 = vec3(d, hx - h, 0.0);
    vec3 v2 = vec3(0.0, hz - h, d);
    vNormal = normalize(cross(v2, v1));
    
    gl_Position = gl_ModelViewProjectionMatrix * pos;
}
)";

const char* terrainFS = R"(
#version 120
varying vec3 vNormal;
varying vec3 vWorldPos;
varying float vHeight;

uniform vec3 lightDir; // Direction TO light

void main() {
    vec3 N = normalize(vNormal);
    vec3 L = normalize(lightDir);
    
    float diff = max(dot(N, L), 0.0);
    
    // Base green color
    vec3 baseColor = vec3(0.2, 0.6, 0.2);
    // Darken in valleys?
    // baseColor *= 0.5 + 0.5 * smoothstep(-5.0, 5.0, vHeight);
    
    vec3 ambient = vec3(0.2, 0.2, 0.2) * baseColor;
    vec3 diffuse = baseColor * diff;
    
    gl_FragColor = vec4(ambient + diffuse, 1.0);
}
)";

int main(){
    Display* d = XOpenDisplay(nullptr);
    if(!d){ std::cerr << "XOpenDisplay failed\n"; return -1; }
    int screen = DefaultScreen(d);
    // Request Stencil Buffer
    int attribs[] = { GLX_RGBA, GLX_DEPTH_SIZE, 24, GLX_STENCIL_SIZE, 8, GLX_DOUBLEBUFFER, None };
    XVisualInfo* vi = glXChooseVisual(d, screen, attribs);
    if(!vi){ std::cerr << "glXChooseVisual failed\n"; return -1; }
    Colormap cmap = XCreateColormap(d, RootWindow(d, vi->screen), vi->visual, AllocNone);
    XSetWindowAttributes swa; swa.colormap = cmap; swa.event_mask = ExposureMask | KeyPressMask | KeyReleaseMask;
    Window win = XCreateWindow(d, RootWindow(d, vi->screen), 0,0,960,600, 0, vi->depth, InputOutput, vi->visual, CWColormap|CWEventMask, &swa);
    XStoreName(d, win, "ExplorationIK");
    XMapWindow(d, win);
    GLXContext ctx = glXCreateContext(d, vi, nullptr, True);
    if(!ctx){ std::cerr << "glXCreateContext failed\n"; return -1; }
    glXMakeCurrent(d, win, ctx);

    // --- Init Shaders ---
    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &terrainVS, nullptr);
    glCompileShader(vs);
    checkShaderError(vs, "Vertex");

    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &terrainFS, nullptr);
    glCompileShader(fs);
    checkShaderError(fs, "Fragment");

    GLuint terrainProg = glCreateProgram();
    glAttachShader(terrainProg, vs);
    glAttachShader(terrainProg, fs);
    glLinkProgram(terrainProg);
    checkProgramError(terrainProg, "Program");

    // --- Init VBO for Terrain Grid ---
    // N=100, cell=0.5f. Grid from -25 to +25.
    std::vector<float> gridVerts;
    std::vector<unsigned int> gridIndices;
    const int N = 100;
    const float cell = 0.5f;
    float half = N * cell * 0.5f;
    
    // Generate Vertices (x, 0, z)
    for(int j=0; j<N; ++j){
        for(int i=0; i<N; ++i){
             float x = -half + i*cell;
             float z = -half + j*cell;
             gridVerts.push_back(x);
             gridVerts.push_back(0.0f);
             gridVerts.push_back(z);
        }
    }
    
    // Generate Indices (Triangles)
    for(int j=0; j<N-1; ++j){
        for(int i=0; i<N-1; ++i){
            unsigned int idx = j * N + i;
            // Quad split into 2 triangles
            gridIndices.push_back(idx);
            gridIndices.push_back(idx + N);
            gridIndices.push_back(idx + 1);
            
            gridIndices.push_back(idx + 1);
            gridIndices.push_back(idx + N);
            gridIndices.push_back(idx + N + 1);
        }
    }
    
    GLuint gridVBO, gridIBO;
    glGenBuffers(1, &gridVBO);
    glBindBuffer(GL_ARRAY_BUFFER, gridVBO);
    glBufferData(GL_ARRAY_BUFFER, gridVerts.size()*sizeof(float), gridVerts.data(), GL_STATIC_DRAW);
    
    glGenBuffers(1, &gridIBO);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gridIBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, gridIndices.size()*sizeof(unsigned int), gridIndices.data(), GL_STATIC_DRAW);
    
    // --- Input State ---
    std::map<KeySym, bool> keyState;
    auto lastTime = std::chrono::high_resolution_clock::now();

    // --- Bee & Camera Setup ---
    Bee bee;
    // Load Textures
    bee.texNormal = LoadTexture2D("/home/un_iheng/SchoolWork/GL/Final_work/Faithful32x-1.21/textures/entity/bee/bee.png");
    bee.texNectar = LoadTexture2D("/home/un_iheng/SchoolWork/GL/Final_work/Faithful32x-1.21/textures/entity/bee/bee_nectar.png");
    
    CameraMode camMode = THIRD_PERSON; // Default to 3rd person as requested
    float camDist = 5.0f;
    float camHeight = 2.5f;

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    // Enable color tracking for materials so glColor3f works with lighting
    // User wants shadows to show original color -> Ambient should track color too
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    // Disable specular on materials to avoid "whitish" washout
    float black[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, black);

    float light_pos[4] = {5.f, 10.f, 5.f, 1.f};
    glLightfv(GL_LIGHT0, GL_POSITION, light_pos);
    // Initial material color (will be overridden by glColor3f)
    float white[4] = {0.8f,0.8f,0.8f,1.f};
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, white);

    int width=1280, height=800;
    float aspect = (float)width/(float)height;
    // Increased Far plane from 200.f to 500.f for better distance visibility
    Mat4 P = matPerspective(80.f, aspect, 0.1f, 500.f);
    Vec3 eye{0.f, 2.f, 6.f};
    float yaw = -90.f, pitch = -15.f;
    auto forward = [&](){
        const float PI = 3.1415926535f;
        float cy = std::cos(yaw*PI/180.f), sy = std::sin(yaw*PI/180.f);
        float cp = std::cos(pitch*PI/180.f), sp = std::sin(pitch*PI/180.f);
        return Vec3{ cy*cp, sp, sy*cp };
    };
    Vec3 center = vadd(eye, forward());
    Mat4 V = matLookAt(eye, center, Vec3{0,1,0});
    glMatrixMode(GL_PROJECTION); glLoadMatrixf(P.data());
    glMatrixMode(GL_MODELVIEW); glLoadMatrixf(V.data());

    // N and cell defined above
    // const int N = 100;
    // const float cell = 0.5f;
    float amp = 8.0f;
    float freq = 0.03f;
    const float delta = 0.5f; // normal sampling delta
    int seed = 1337;
    Perlin2D perlin(seed);
    float offsetX = 0.f, offsetZ = 0.f; // infinite scroll offsets
    bool wireframe = false;
    
    // Place a few procedural trees (fractal trees) as clickable targets
    // Their positions should be fixed relative to the world (so they move when we scroll offset)
    // But currently, 'targets' are fixed in view space in the loop below?
    // No, let's make them world-space based.
    // We'll generate them dynamically based on current view area or just keep a fixed set for now.
    // But user wants "fixed in scene".
    // The simplest way: Define their world coordinates. 
    // When rendering terrain, we use (x+offsetX, z+offsetZ) for noise.
    // So "world space" means (x+offsetX, z+offsetZ).
    // The camera is at (0,0,0) locally but effectively moves through the world.
    // Wait, the implementation of terrain is:
    // h(x,z) = noise(freq*(x+offsetX), freq*(z+offsetZ)).
    // So (x,z) are local coordinates relative to camera.
    // If we want fixed trees, we should pick world coordinates (wx, wz).
    // Then local position is (wx - offsetX, wz - offsetZ).
    // And we only draw them if they are within the visible range (e.g. -50 to 50).
    
    struct WorldObject {
        float wx, wz;
        float wy; // base height offset if needed, but usually 0 and we sample terrain height
    };
    std::vector<WorldObject> worldTrees;
    // Generate some random trees in a large area
    Perlin2D treeNoise(seed + 999); // separate seed for distribution
    for(int i=-20; i<=20; ++i){
        for(int j=-20; j<=20; ++j){
            // sparse distribution
            float n = treeNoise.noise(i*0.5f, j*0.5f);
            if(n > 0.55f) {
                worldTrees.push_back({i*10.f + n*5.f, j*10.f + n*5.f, 0.f});
            }
        }
    }
    
    // We will update 'targets' every frame based on visible worldTrees
    std::vector<Vec3> targets;
    int hovered = -1;
    IKSolver ik; ik.base = Vec3{0, 2.0f, -2.0f};
    ik.joints = {
        {ik.base, Vec3{0,1,0}, 0.f, -1.5f, 1.5f, 1.2f},
        {ik.base, Vec3{1,0,0}, 0.f, -1.0f, 1.0f, 1.0f},
        {ik.base, Vec3{1,0,0}, 0.f, -1.0f, 1.0f, 0.8f}
    };

    // Create a fractal tree mesh once
    Mesh treeMesh = makeFractalTree(4, 1.5f, 30.f, 0.2f);

    // Create Display List for the Tree (Optimization)
    GLuint treeDisplayList = glGenLists(1);
    glNewList(treeDisplayList, GL_COMPILE);
    glBegin(GL_TRIANGLES);
    for(size_t i=0; i<treeMesh.indices.size(); ++i){
        unsigned idx = treeMesh.indices[i];
        Vec3 p = treeMesh.positions[idx];
        Vec3 n = treeMesh.normals[idx];
        glNormal3f(n.x, n.y, n.z);
        glVertex3f(p.x, p.y, p.z);
    }
    glEnd();
    glEndList();
    
    ProceduralSky sky;
    float timeOfDay = 10.0f; // Start at 10 AM
    float turbidity = 2.5f;

    // Pre-compute shadow offsets for soft shadows to prevent jittering
    // User feedback: "Too laggy". Reduce samples to improve FPS (refresh rate).
    // Increased update frequency by reducing workload per frame.
    int numShadowSamples = 36; // Reduced from 72 to 36 for performance
    std::vector<Vec2> shadowOffsets;
    {
        std::mt19937 gen(12345);
        std::normal_distribution<float> d(0.0f, 1.0f);
        for(int i=0; i<numShadowSamples; ++i) {
            shadowOffsets.push_back({d(gen), d(gen)});
        }
    }

    glViewport(0,0,width,height);
    for(;;){
        // Time & Smooth Movement
        auto now = std::chrono::high_resolution_clock::now();
        float dt = std::chrono::duration<float>(now - lastTime).count();
        lastTime = now;
        
        // Momentum / Inertia Logic
        static float curSpeedX = 0.0f; // Local Forward/Back speed
        static float curRotYaw = 0.0f;
        static float curRotPitch = 0.0f;
        
        // Target speeds (Max speed)
        // User wants faster movement but "divided into multiple frames" -> Inertia
        float targetSpeedX = 0.0f;
        float targetRotYaw = 0.0f;
        float targetRotPitch = 0.0f;
        
        // Tuned parameters for "silky smooth" feel
        // Higher FPS (from reduced shadow samples) + Lower Inertia = Smoother micro-adjustments
        const float maxMoveSpeed = 15.0f; 
        const float maxRotSpeed = 50.0f;  // Reduced from 80 to 50 for control
        const float inertia = 2.0f;       // Reduced from 5.0 to 2.0 for smoother/slidier feel
        
        if(keyState[XK_w] || keyState[XK_W]) targetSpeedX += maxMoveSpeed;
        if(keyState[XK_s] || keyState[XK_S]) targetSpeedX -= maxMoveSpeed;
        
        if(keyState[XK_a] || keyState[XK_A]) targetRotYaw -= maxRotSpeed;
        if(keyState[XK_d] || keyState[XK_D]) targetRotYaw += maxRotSpeed;
        
        if(keyState[XK_Up])   targetRotPitch += maxRotSpeed;
        if(keyState[XK_Down]) targetRotPitch -= maxRotSpeed;
        
        // --- Mode Switching ---
        static bool tabPressed = false;
        if(keyState[XK_Tab]) {
            if(!tabPressed) {
                camMode = (camMode == FIRST_PERSON) ? THIRD_PERSON : FIRST_PERSON;
                tabPressed = true;
                std::cout << "Camera Mode: " << (camMode == FIRST_PERSON ? "First Person" : "Third Person") << "\n";
            }
        } else {
            tabPressed = false;
        }

        // Smoothly interpolate current speed towards target speed
        // v_new = v_old + (target - v_old) * inertia * dt
        float t = inertia * dt;
        if(t > 1.0f) t = 1.0f;
        
        curSpeedX += (targetSpeedX - curSpeedX) * t;
        curRotYaw += (targetRotYaw - curRotYaw) * t;
        curRotPitch += (targetRotPitch - curRotPitch) * t;
        
        // Apply movement
        // Stop completely if very small to prevent micro-drifting
        if(std::abs(curSpeedX) < 0.01f) curSpeedX = 0.0f;
        if(std::abs(curRotYaw) < 0.01f) curRotYaw = 0.0f;
        if(std::abs(curRotPitch) < 0.01f) curRotPitch = 0.0f;
        
        if(curSpeedX != 0.0f) {
            Vec3 f = forward();
            offsetX += f.x * curSpeedX * dt;
            offsetZ += f.z * curSpeedX * dt;
        }
        
        yaw += curRotYaw * dt;
        pitch += curRotPitch * dt;
        
        // Clamp pitch
        if(pitch > 89.f) pitch = 89.f;
        if(pitch < -89.f) pitch = -89.f;

        // Update Sky
        sky.setTurbidity(turbidity);
        sky.update(timeOfDay);
        const SkyState& s = sky.getState();
        
        // --- Camera & Bee Position Update ---
        // Define height function for camera placement
        auto h_cam = [&](float x, float z){ return amp * perlin.noise(freq*(x + offsetX), freq*(z + offsetZ)); };
        float terrainH = h_cam(0, 0); // Height at bee position (0,0 in view)
        
        float beeTargetY = terrainH + 2.0f; 
        Vec3 beePosView = {0, beeTargetY, 0}; 
        
        if(camMode == FIRST_PERSON) {
            eye = beePosView;
            // Update center based on camera yaw/pitch
            // NOTE: We must update the global 'yaw' and 'pitch' from 'bee.yaw'/'bee.pitch' 
            // because 'forward()' uses them.
            // Or better, make forward() take arguments. 
            // For now, let's just use the updated bee values.
            // (They were updated above: yaw = bee.yaw; pitch = bee.pitch;)
            center = vadd(eye, forward());
        } else {
            // Third Person
            Vec3 f = forward();
            eye.x = beePosView.x - f.x * camDist;
            eye.z = beePosView.z - f.z * camDist;
            eye.y = beePosView.y + camHeight - f.y * camDist;
            center = beePosView;
        }
        
        // Update View Matrix
        aspect = (float)width/(float)height;
        // Fix Sky Hole: Increase Far Plane to 1000.0f to accommodate larger Sky Sphere
        P = matPerspective(80.f, aspect, 0.1f, 1000.f);
        V = matLookAt(eye, center, Vec3{0,1,0});
        
        // Update Light
        // Directional light: w=0. Position is -Direction.
        // User said: directionalLightDir = -sunDir (light comes FROM sun).
        // OpenGL GL_POSITION with w=0 specifies direction TO light source.
        // So we should use sunDir directly as GL_POSITION.
        // sunDir is vector pointing to sun.
        float light_pos[4] = {s.sunDir.x, s.sunDir.y, s.sunDir.z, 0.0f};
        glLightfv(GL_LIGHT0, GL_POSITION, light_pos);
        
        // Light Color
        float lightColor[4] = {s.sunColor.x, s.sunColor.y, s.sunColor.z, 1.0f};
        glLightfv(GL_LIGHT0, GL_DIFFUSE, lightColor);
        glLightfv(GL_LIGHT0, GL_SPECULAR, lightColor);
        // Ambient
        float amb[4] = {s.ambientColor.x, s.ambientColor.y, s.ambientColor.z, 1.0f};
        glLightfv(GL_LIGHT0, GL_AMBIENT, amb);
        
        // Reduce global ambient to avoid double-brightness and washout
        // We rely on Light0's ambient for the main shadow fill
        float globalAmb[4] = {0.05f, 0.05f, 0.05f, 1.0f};
        glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmb);

        // Clear
        glClearColor(0.5f, 0.7f, 1.0f, 1.0f); // Fallback
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        
        // Use the P and V matrices computed above (with zFar=2000 and correct Camera mode)
        glMatrixMode(GL_PROJECTION); glLoadMatrixf(P.data());
        glMatrixMode(GL_MODELVIEW); glLoadMatrixf(V.data());

        // Draw Sky
        // We need to draw sky centered at eye, but with depth disabled (handled in draw)
        // Ensure ModelView is set (it is)
        sky.draw(eye);
        
        // FORCE RESTORE DEPTH STATE as per user instruction
        // This ensures subsequent draws (Terrain, Bee) work correctly
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, gridIBO);
        if(wireframe) glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        else glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        
        // Use GL_UNSIGNED_SHORT for compatibility
        glDrawElements(GL_TRIANGLES, gridIndices.size(), GL_UNSIGNED_SHORT, 0);
        
        glDisableClientState(GL_VERTEX_ARRAY);
        
        // Update camera height based on terrain at (0,0) relative to camera
        // (Removed redundant update that was causing conflicts and double calculations)
        // The camera position is now fully handled by the Bee Logic block above.
        // float terrainH = amp * perlin.noise(freq*(eye.x + offsetX), freq*(eye.z + offsetZ));
        // eye.y = terrainH + 6.0f; // Keep camera 6.0 units above ground (higher perspective)

        // Draw Bee (Only in Third Person)
        if(camMode == THIRD_PERSON) {
            glDisable(GL_LIGHTING); // Ensure visibility regardless of lights
            
            // 1. Draw Debug Cube at Center (Red)
            // This cube is at the exact point the camera is looking at.
            glPushMatrix();
            glTranslatef(beePosView.x, beePosView.y, beePosView.z);
            
            // Draw Red Wireframe Cube for Debug
            glColor3f(1, 0, 0);
            glLineWidth(3);
            glBegin(GL_LINES);
            // Bottom
            glVertex3f(-0.5, -0.5, -0.5); glVertex3f( 0.5, -0.5, -0.5);
            glVertex3f( 0.5, -0.5, -0.5); glVertex3f( 0.5, -0.5,  0.5);
            glVertex3f( 0.5, -0.5,  0.5); glVertex3f(-0.5, -0.5,  0.5);
            glVertex3f(-0.5, -0.5,  0.5); glVertex3f(-0.5, -0.5, -0.5);
            // Top
            glVertex3f(-0.5,  0.5, -0.5); glVertex3f( 0.5,  0.5, -0.5);
            glVertex3f( 0.5,  0.5, -0.5); glVertex3f( 0.5,  0.5,  0.5);
            glVertex3f( 0.5,  0.5,  0.5); glVertex3f(-0.5,  0.5,  0.5);
            glVertex3f(-0.5,  0.5,  0.5); glVertex3f(-0.5,  0.5, -0.5);
            // Verticals
            glVertex3f(-0.5, -0.5, -0.5); glVertex3f(-0.5,  0.5, -0.5);
            glVertex3f( 0.5, -0.5, -0.5); glVertex3f( 0.5,  0.5, -0.5);
            glVertex3f( 0.5, -0.5,  0.5); glVertex3f( 0.5,  0.5,  0.5);
            glVertex3f(-0.5, -0.5,  0.5); glVertex3f(-0.5,  0.5,  0.5);
            glEnd();
            
            // 2. Draw Bee
            // Rotate Bee to match yaw/pitch
            glRotatef(-yaw, 0, 1, 0); // Yaw (negative because OpenGL rotation)
            glRotatef(pitch, 1, 0, 0); // Pitch
            bee.draw();
            
            glPopMatrix();
            glEnable(GL_LIGHTING);
        }

        // Update visible targets based on current offset
        targets.clear();
        float half = N * cell * 0.5f;
        // Define height function here so it can be used for trees
        // Renamed 'h' to 'h_tree' or just reuse h_cam if logic is same (it is)
        auto h_tree = [&](float x, float z){ return amp * perlin.noise(freq*(x + offsetX), freq*(z + offsetZ)); };

        for(const auto& wt : worldTrees){
            // local position
            float lx = wt.wx - offsetX;
            float lz = wt.wz - offsetZ;
            // check bounds
            if(lx > -half && lx < half && lz > -half && lz < half){
                 // Calculate height at this position
                 float ly = h_tree(lx, lz);
                 // Add a bit of offset so tree sits on ground
                 targets.push_back(Vec3{lx, ly, lz});
            }
        }
        
        for(int j=0;j<N-1;j++){
            for(int i=0;i<N-1;i++){
                float x0 = -half + i*cell;
                float z0 = -half + j*cell;
                float x1 = x0 + cell;
                float z1 = z0 + cell;
                
                auto normAt = [&](float x, float z){
                    // Use h_cam (global height function) instead of undefined 'h'
                    // We need to capture h_cam or just access it since it is defined in main scope
                    // But normAt is defined inside loop.
                    // Let's redefine h locally for clarity or use h_cam.
                    // Re-using h_cam which is defined above:
                    // auto h_cam = [&](float x, float z){ return amp * perlin.noise(freq*(x + offsetX), freq*(z + offsetZ)); };
                    
                    float hx1 = h_cam(x+delta, z), hx0 = h_cam(x-delta, z);
                    float hz1 = h_cam(x, z+delta), hz0 = h_cam(x, z-delta);
                    Vec3 dx{2*delta, hx1 - hx0, 0};
                    Vec3 dz{0, hz1 - hz0, 2*delta};
                    Vec3 n = vnorm(vcross(dz, dx));
                    return n;
                };
                float y00 = h_cam(x0,z0); Vec3 n00 = normAt(x0,z0);
                float y10 = h_cam(x1,z0); Vec3 n10 = normAt(x1,z0);
                float y01 = h_cam(x0,z1); Vec3 n01 = normAt(x0,z1);
                float y11 = h_cam(x1,z1); Vec3 n11 = normAt(x1,z1);

                // Green terrain color
                glColor3f(0.2f, 0.6f, 0.2f); 

                glBegin(GL_TRIANGLES);
                glNormal3f(n00.x,n00.y,n00.z); glVertex3f(x0,y00,z0);
                glNormal3f(n10.x,n10.y,n10.z); glVertex3f(x1,y10,z0);
                glNormal3f(n11.x,n11.y,n11.z); glVertex3f(x1,y11,z1);

                glNormal3f(n00.x,n00.y,n00.z); glVertex3f(x0,y00,z0);
                glNormal3f(n11.x,n11.y,n11.z); glVertex3f(x1,y11,z1);
                glNormal3f(n01.x,n01.y,n01.z); glVertex3f(x0,y01,z1);
                glEnd();
            }
        }
        // draw targets as small colored points
        glPointSize(6);
        glBegin(GL_POINTS);
        for(size_t idx=0; idx<targets.size(); ++idx){
            if((int)idx == hovered) glColor3f(1,0,0); else glColor3f(0,1,1);
            glVertex3f(targets[idx].x, targets[idx].y, targets[idx].z);
        }
        glEnd();

        // Draw Shadows (Soft Shadows with Gaussian Distribution)
        // Only draw if sun is above horizon
        if(s.sunDir.y > 0.05f) {
            glDisable(GL_LIGHTING);
            glEnable(GL_BLEND);
            // Use multiplicative blending for shadow accumulation: Dest = Dest * (1 - Alpha)
            // This prevents saturation and properly accumulates "darkness"
            glBlendFunc(GL_ZERO, GL_ONE_MINUS_SRC_ALPHA);
            glDepthMask(GL_FALSE); 
            
            // Enable Stencil Test to prevent self-shadowing artifacts (double darkening on joints/overlap)
            glEnable(GL_STENCIL_TEST);

            // Use pre-computed offsets to prevent jittering
            float spreadAngle = 0.012f; // Reduced spread to ~1 degree as requested
            
            // Basis vectors for the sun plane
            Vec3 sunUp = {0, 1, 0};
            if (std::abs(s.sunDir.y) > 0.99f) sunUp = {0, 0, 1};
            Vec3 sunRight = vnorm(vcross(s.sunDir, sunUp));
            sunUp = vnorm(vcross(sunRight, s.sunDir));

            // Alpha per ray calculation:
            // Target total opacity ~0.6
            // (1 - alpha)^N = 1 - 0.6 = 0.4
            // alpha = 1 - 0.4^(1/N)
            float totalOpacity = 0.6f;
            float alphaPerRay = 1.0f - std::pow(1.0f - totalOpacity, 1.0f / numShadowSamples);

            // Optimization: Pre-calculate ground heights for the main shadow ray
            // This avoids calling expensive noise function 72 times per vertex per frame
            std::vector<float> shadowGroundHeights;
            shadowGroundHeights.reserve(targets.size() * treeMesh.indices.size());
            float sunY_main = std::max(0.1f, s.sunDir.y);
            
            for(const auto& t : targets) {
                 for(size_t i=0; i<treeMesh.indices.size(); ++i){
                    unsigned idx = treeMesh.indices[i];
                    Vec3 p = treeMesh.positions[idx];
                    Vec3 P_world = {p.x + t.x, p.y + t.y, p.z + t.z};
                    
                    // Project using main sun direction
                    float k = (P_world.y - t.y) / sunY_main;
                    float sx = P_world.x - k * s.sunDir.x;
                    float sz = P_world.z - k * s.sunDir.z;
                    
                    shadowGroundHeights.push_back(h_cam(sx, sz));
                 }
            }

            for(int k=0; k<numShadowSamples; ++k) {
                // Use pre-computed Gaussian offsets
                float rX = shadowOffsets[k].x * spreadAngle;
                float rY = shadowOffsets[k].y * spreadAngle;
                
                // Construct perturbed light direction
                Vec3 rayDir = s.sunDir;
                rayDir = vadd(rayDir, vmul(sunRight, rX));
                rayDir = vadd(rayDir, vmul(sunUp, rY));
                rayDir = vnorm(rayDir);

                // Clear stencil for this pass
                // We only care about 1 bit, but clearing whole buffer is simple
                glClear(GL_STENCIL_BUFFER_BIT);
                
                // Write 1 to stencil where we draw shadow
                glStencilFunc(GL_NOTEQUAL, 1, 0xFF); // Pass if stencil != 1
                glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE); // Replace with ref (1) if passed

                glColor4f(0.0f, 0.0f, 0.0f, alphaPerRay); 

                glBegin(GL_TRIANGLES);
                size_t cacheIdx = 0;
                for(const auto& t : targets) {
                    float sunY = std::max(0.1f, rayDir.y); 
                    
                    for(size_t i=0; i<treeMesh.indices.size(); ++i){
                        unsigned idx = treeMesh.indices[i];
                        Vec3 p = treeMesh.positions[idx];
                        
                        // Vertex World Pos
                        Vec3 P_world = {p.x + t.x, p.y + t.y, p.z + t.z};
                        
                        // Project using THIS ray
                        float k = (P_world.y - t.y) / sunY;
                        
                        float sx = P_world.x - k * rayDir.x;
                        float sz = P_world.z - k * rayDir.z;
                        
                        float sy = shadowGroundHeights[cacheIdx++] + 0.05f; 
                        
                        glVertex3f(sx, sy, sz);
                    }
                }
                glEnd();
            }

            glDisable(GL_STENCIL_TEST);
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);
            glEnable(GL_LIGHTING);
        }

        // Draw fractal trees at target locations
        // Use Display List for better performance
        glColor3f(0.55f, 0.27f, 0.07f); // SaddleBrown
        for(const auto& t : targets) {
            glPushMatrix();
            glTranslatef(t.x, t.y, t.z);
            glCallList(treeDisplayList);
            glPopMatrix();
        }

        // run IK toward hovered target
        if(hovered>=0){ ik.solveCCD(targets[hovered], 10, 0.01f); }
        ik.computePositions();
        // draw a simple arm (lines)
        glDisable(GL_LIGHTING);
        glLineWidth(4);
        glBegin(GL_LINE_STRIP);
        glColor3f(1,1,0);
        glVertex3f(ik.base.x, ik.base.y, ik.base.z);
        Vec3 acc = ik.base;
        for(const auto& j: ik.joints){
            acc = vadd(acc, Vec3{0,0,j.length});
            glVertex3f(acc.x, acc.y, acc.z);
        }
        glEnd();
        glEnable(GL_LIGHTING);

        glXSwapBuffers(d, win);
        while(XPending(d)){
            XEvent e; XNextEvent(d, &e);
            if(e.type == KeyPress){
                KeySym ks = XLookupKeysym(&e.xkey, 0);
                keyState[ks] = true;
                
                if(ks == XK_Escape) goto exit_loop;
                
                if(ks == XK_q || ks == XK_Q){ wireframe = !wireframe; std::cout << "wireframe=" << wireframe << "\n"; }
                if(ks == XK_z || ks == XK_Z){ amp *= 1.1f; std::cout << "amp=" << amp << "\n"; }
                if(ks == XK_x || ks == XK_X){ amp /= 1.1f; std::cout << "amp=" << amp << "\n"; }
                if(ks == XK_c || ks == XK_C){ freq *= 1.1f; std::cout << "freq=" << freq << "\n"; }
                if(ks == XK_v || ks == XK_V){ freq /= 1.1f; std::cout << "freq=" << freq << "\n"; }
                if(ks == XK_r || ks == XK_R){ seed++; perlin = Perlin2D(seed); std::cout << "seed=" << seed << "\n"; }
                if(ks == XK_bracketleft){ timeOfDay -= 0.2f; if(timeOfDay < 6.0f) timeOfDay = 6.0f; std::cout << "Time: " << timeOfDay << "\n"; }
                if(ks == XK_bracketright){ timeOfDay += 0.2f; if(timeOfDay > 18.0f) timeOfDay = 18.0f; std::cout << "Time: " << timeOfDay << "\n"; }
                if(ks == XK_t || ks == XK_T){ turbidity += 0.1f; if(turbidity > 10.f) turbidity = 10.f; std::cout << "Turbidity: " << turbidity << "\n"; }
                if(ks == XK_g || ks == XK_G){ turbidity -= 0.1f; if(turbidity < 1.0f) turbidity = 1.0f; std::cout << "Turbidity: " << turbidity << "\n"; }
            }
            if(e.type == KeyRelease){
                 bool isRepeat = false;
                 if(XEventsQueued(d, QueuedAfterReading)){
                     XEvent next;
                     XPeekEvent(d, &next);
                     if(next.type == KeyPress && next.xkey.time == e.xkey.time && next.xkey.keycode == e.xkey.keycode){
                         isRepeat = true;
                     }
                 }
                 if(!isRepeat){
                     KeySym ks = XLookupKeysym(&e.xkey, 0);
                     keyState[ks] = false;
                 }
            }
            if(e.type == ButtonPress){
                // simple center ray: origin is eye, direction is forward()
                Vec3 ro = eye;
                Vec3 rd = vnorm(forward());
                hovered = -1; float bestT = 1e9f;
                for(size_t i=0;i<targets.size();++i){
                    float t; if(intersectRaySphere(ro, rd, targets[i], 0.6f, t)){
                        if(t < bestT){ bestT = t; hovered = (int)i; }
                    }
                }
                if(e.xbutton.button == Button3){
                    std::vector<unsigned char> pix(width*height*3);
                    glReadPixels(0,0,width,height, GL_RGB, GL_UNSIGNED_BYTE, pix.data());
                    std::ofstream ofs("screenshot.ppm", std::ios::binary);
                    ofs << "P6\n" << width << " " << height << "\n255\n";
                    for(int y=height-1; y>=0; --y){
                        ofs.write(reinterpret_cast<char*>(pix.data()+y*width*3), width*3);
                    }
                    ofs.close();
                    std::cout << "saved screenshot.ppm\n";
                }
            }
        }
    }
exit_loop:
    XDestroyWindow(d, win);
    glXDestroyContext(d, ctx);
    XCloseDisplay(d);
    return 0;
}
