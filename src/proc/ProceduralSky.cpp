#include "ProceduralSky.h"
#include <GL/gl.h>
#include <algorithm>
#include <iostream>

#ifndef M_PI
#define M_PI 3.14159265359f
#endif

// Helper: deg2rad
static float deg2rad(float deg) {
    return deg * M_PI / 180.0f;
}

static float rad2deg(float rad) {
    return rad * 180.0f / M_PI;
}

static float saturate(float v) {
    return std::max(0.0f, std::min(1.0f, v));
}

// --- Cloud Noise Helpers ---
static float fract(float x) { return x - std::floor(x); }
static Vec2 v2add(Vec2 a, Vec2 b) { return {a.x + b.x, a.y + b.y}; }
static float v2dot(Vec2 a, Vec2 b) { return a.x * b.x + a.y * b.y; }
static float v2len(Vec2 a) { return std::sqrt(a.x*a.x + a.y*a.y); }

static float hash1(Vec2 n) {
    float d = v2dot(n, {127.1f, 311.7f});
    return fract(std::sin(d) * 43758.5453f);
}

static float lerp(float a, float b, float t) {
    return a + (b - a) * t;
}

// Simple Value Noise for Domain Warping
static float noise2D(Vec2 p) {
    Vec2 i = {std::floor(p.x), std::floor(p.y)};
    Vec2 f = {fract(p.x), fract(p.y)};
    
    // Cubic Hermite Spline: t*t*(3-2*t)
    Vec2 u = {f.x*f.x*(3.0f - 2.0f*f.x), f.y*f.y*(3.0f - 2.0f*f.y)};
    
    float a = hash1(i);
    float b = hash1(v2add(i, {1.0f, 0.0f}));
    float c = hash1(v2add(i, {0.0f, 1.0f}));
    float d = hash1(v2add(i, {1.0f, 1.0f}));
    
    return lerp(lerp(a, b, u.x), lerp(c, d, u.x), u.y);
}

// FBM Helper for Value Noise
static float fbm(Vec2 p) {
    float value = 0.0f;
    float amplitude = 0.5f;
    float frequency = 1.0f;
    for (int i = 0; i < 4; i++) {
        value += amplitude * noise2D({p.x * frequency, p.y * frequency});
        frequency *= 2.0f;
        amplitude *= 0.5f;
    }
    return value;
}

// Worley Noise
// Returns minimal distance F1
// Also modifies cellIDOut if needed for randomization
static float worley2D(Vec2 p, float& cellRndOut) {
    Vec2 Pi = {std::floor(p.x), std::floor(p.y)};
    Vec2 Pf = {fract(p.x), fract(p.y)};
    
    float minDist = 1.0f;
    float closestHash = 0.0f;
    
    for(int j=-1; j<=1; ++j) {
        for(int i=-1; i<=1; ++i) {
            Vec2 neighbor = {(float)i, (float)j};
            Vec2 pointHashLoc = v2add(Pi, neighbor);
            
            // Hash2 equivalent: use hash1 with offset
            float h1 = hash1(pointHashLoc);
            float h2 = hash1(v2add(pointHashLoc, {19.19f, 19.19f})); 
            Vec2 feature = {h1, h2};
            
            Vec2 diff = v2add(neighbor, v2add(feature, {-Pf.x, -Pf.y})); // neighbor + feature - Pf
            float dist = v2len(diff);
            
            if(dist < minDist) {
                minDist = dist;
                closestHash = h1; // Store hash of closest cell for radius variation
            }
        }
    }
    cellRndOut = closestHash;
    return minDist;
}

static float smoothstep_custom(float edge0, float edge1, float x) {
    float t = saturate((x - edge0) / (edge1 - edge0));
    return t * t * (3.0f - 2.0f * t);
}

ProceduralSky::ProceduralSky() {
    state.timeOfDay = 12.0f;
    state.turbidity = 2.5f;
    state.exposure = 1.0f;
}

void ProceduralSky::setTurbidity(float t) {
    manualTurbidity = true;
    manualTurbidityValue = t;
}

void ProceduralSky::update(float timeOfDay, int dayOfYear) {
    state.timeOfDay = timeOfDay;
    
    // --- B. Time -> Sun Direction ---
    float latRad = deg2rad(40.0f); // Latitude 40 deg
    
    // 1. Declination
    float declination = deg2rad(23.44f) * std::sin(2.0f * M_PI / 365.0f * (float)(dayOfYear - 81));
    
    // 2. Hour Angle
    float hourAngle = deg2rad(15.0f * (timeOfDay - 12.0f));
    
    // 3. Solar Altitude (h)
    float sinLat = std::sin(latRad);
    float cosLat = std::cos(latRad);
    float sinDec = std::sin(declination);
    float cosDec = std::cos(declination);
    float cosH = std::cos(hourAngle);
    float sinH = std::sin(hourAngle);
    
    float sinAltitude = sinLat * sinDec + cosLat * cosDec * cosH;
    float altitude = std::asin(sinAltitude); // h
    
    // 4. Solar Azimuth (A)
    // A = atan2( -sinH, tanDec*cosLat - sinLat*cosH )
    float tanDec = std::tan(declination);
    float azimuth = std::atan2(-sinH, tanDec * cosLat - sinLat * cosH);
    
    // 5. Sun Direction in ENU
    float cosAltitude = std::cos(altitude);
    // sunDirENU = (cos(h)*sin(A), sin(h), cos(h)*cos(A))
    // Note: User formula: sunDir = [ cosh*sinA, sinh, cosh*cosA ]
    float enuX = cosAltitude * std::sin(azimuth);
    float enuY = sinAltitude;
    float enuZ = cosAltitude * std::cos(azimuth);
    
    // Convert to GL coordinates: GL X = ENU X, GL Y = ENU Y, GL Z = -ENU Z
    state.sunDir = vnorm(Vec3{enuX, enuY, -enuZ});
    
    // --- E. Time-bound parameters ---
    if(manualTurbidity) {
        state.turbidity = manualTurbidityValue;
    } else {
        // Turbidity T(t)
        // 06:00 T=4.5, 10:00 T=3.0, 12:00 T=2.5, 16:00 T=3.0, 18:00 T=4.8
        // Simple interpolation
        if (timeOfDay < 6.0f) state.turbidity = 4.5f;
        else if (timeOfDay < 10.0f) state.turbidity = 4.5f + (3.0f - 4.5f) * (timeOfDay - 6.0f) / 4.0f;
        else if (timeOfDay < 12.0f) state.turbidity = 3.0f + (2.5f - 3.0f) * (timeOfDay - 10.0f) / 2.0f;
        else if (timeOfDay < 16.0f) state.turbidity = 2.5f + (3.0f - 2.5f) * (timeOfDay - 12.0f) / 4.0f;
        else if (timeOfDay < 18.0f) state.turbidity = 3.0f + (4.8f - 3.0f) * (timeOfDay - 16.0f) / 2.0f;
        else state.turbidity = 4.8f;
    }
    
    // Exposure
    // 12:00 = 1.0, 06/18 = 1.3
    float tDist = std::abs(timeOfDay - 12.0f); // 0 to 12
    state.exposure = 1.0f + 0.3f * saturate((tDist - 2.0f) / 4.0f); // Keep 1.0 around noon +/- 2h, then ramp up
    
    // Recalculate Coefficients
    calculatePerezCoeffs(state.turbidity);
    
    // ThetaS for zenith calc (Solar Zenith Angle)
    // sunDir.y is sin(altitude). Zenith angle = pi/2 - altitude.
    // Or just acos(sunDir.y)
    float thetaS = std::acos(std::max(0.0f, std::min(1.0f, state.sunDir.y)));
    calculateZenith(thetaS, state.turbidity);
    
    // Calculate Sun/Light Color (Transmittance)
    // Air mass
    float thetaS_deg = rad2deg(thetaS);
    float m = 1.0f / (std::cos(thetaS) + 0.15f * std::pow(93.885f - thetaS_deg, -1.253f));
    if(m < 0) m = 100.0f; // Handle horizon edge case
    
    Vec3 betaRGB = {0.008f, 0.014f, 0.030f};
    float tFactor = (0.6f + 0.4f * (state.turbidity / 4.0f));
    betaRGB.x *= tFactor; betaRGB.y *= tFactor; betaRGB.z *= tFactor;
    
    Vec3 transRGB;
    transRGB.x = std::exp(-m * betaRGB.x);
    transRGB.y = std::exp(-m * betaRGB.y);
    transRGB.z = std::exp(-m * betaRGB.z);
    
    // Light Color & Intensity
    // lightIntensity = base * clamp(s.y, 0, 1)^power
    // User requested Base 1.0, Power 1.5
    float intensity = 1.0f * std::pow(std::max(0.01f, state.sunDir.y), 1.5f);
    state.sunColor = vmul(transRGB, intensity);
    
    // Ambient: Base minimum to avoid pitch black at sunset + ratio of sun light
    Vec3 minAmbient = {0.1f, 0.1f, 0.15f}; // Slight blue tint for shadow
    state.ambientColor = vadd(minAmbient, vmul(state.sunColor, 0.6f));
}

float ProceduralSky::perezFunction(float theta, float gamma, const PerezCoeffs& c) const {
    // F(θ, γ; A,B,C,D,E) = (1 + A*exp(B / cosθ)) * (1 + C*exp(D*γ) + E*cos^2(γ))
    // Clamp cosTheta to avoid division by zero
    float cosTheta = std::cos(theta);
    if(cosTheta < 0.01f) cosTheta = 0.01f; 
    
    float part1 = 1.0f + c.A * std::exp(c.B / cosTheta);
    float part2 = 1.0f + c.C * std::exp(c.D * gamma) + c.E * std::cos(gamma) * std::cos(gamma);
    return part1 * part2;
}

void ProceduralSky::calculatePerezCoeffs(float T) {
    // Y
    coeffY.A =  0.1787f*T - 1.4630f;
    coeffY.B = -0.3554f*T + 0.4275f;
    coeffY.C = -0.0227f*T + 5.3251f;
    coeffY.D =  0.1206f*T - 2.5771f;
    coeffY.E = -0.0670f*T + 0.3703f;
    
    // x
    coeffx.A = -0.0193f*T - 0.2592f;
    coeffx.B = -0.0665f*T + 0.0008f;
    coeffx.C = -0.0004f*T + 0.2125f;
    coeffx.D = -0.0641f*T - 0.8989f;
    coeffx.E = -0.0033f*T + 0.0452f;
    
    // y
    coeffy.A = -0.0167f*T - 0.2608f;
    coeffy.B = -0.0950f*T + 0.0092f;
    coeffy.C = -0.0079f*T + 0.2102f;
    coeffy.D = -0.0441f*T - 1.6537f;
    coeffy.E = -0.0109f*T + 0.0529f;
}

void ProceduralSky::calculateZenith(float thetaS, float T) {
    float th = thetaS;
    float th2 = th * th;
    float th3 = th2 * th;
    
    float T2 = T * T;
    
    zenithx = ( 0.00165f*th3 - 0.00374f*th2 + 0.00208f*th )*T2 + 
              (-0.02902f*th3 + 0.06377f*th2 - 0.03202f*th + 0.00394f)*T + 
              ( 0.11693f*th3 - 0.21196f*th2 + 0.06052f*th + 0.25885f);
              
    zenithy = ( 0.00275f*th3 - 0.00610f*th2 + 0.00317f*th )*T2 + 
              (-0.04214f*th3 + 0.08970f*th2 - 0.04153f*th + 0.00516f)*T + 
              ( 0.15346f*th3 - 0.26756f*th2 + 0.06670f*th + 0.26688f);
              
    float chi = (4.0f/9.0f - T/120.0f) * (M_PI - 2.0f*thetaS);
    zenithY = (4.0453f*T - 4.9710f) * std::tan(chi) - 0.2155f*T + 2.4192f;
}

static Vec3 vlerp(const Vec3& a, const Vec3& b, float t) {
    return vadd(a, vmul(vsub(b, a), t));
}

Vec3 ProceduralSky::computeSkyColor(Vec3 viewDir) const {
    float y = std::max(0.0f, viewDir.y); // Height factor
    float sunH = std::max(0.0f, state.sunDir.y); // Sun height (0 to 1)

    // Define colors
    // User requested "perfect blue sky" - brighter and bluer
    // Zenith: Lighter blue (more whiteness added) as requested: "颜色浅一点"
    Vec3 zenithNoon = {0.4f, 0.7f, 1.0f}; 
    // Horizon: Light blue instead of white as requested: "下面白色的区域也变为浅的蓝色"
    Vec3 horizonNoon = {0.75f, 0.85f, 1.0f}; 
    
    Vec3 zenithSunset = {0.1f, 0.1f, 0.35f}; 
    Vec3 horizonSunset = {1.0f, 0.5f, 0.1f};
    
    // Manual turbidity can shift colors slightly (optional, but requested)
    // If turbidity is high, shift horizon to grey/yellow
    if (state.turbidity > 3.0f) {
        float tFactor = (state.turbidity - 3.0f) / 7.0f; // 0 to 1
        horizonNoon = vlerp(horizonNoon, Vec3{0.8f, 0.8f, 0.7f}, saturate(tFactor));
    }

    // Interpolate based on sun height
    float tDay = std::sqrt(sunH); // Non-linear
    Vec3 zenith = vlerp(zenithSunset, zenithNoon, tDay);
    Vec3 horizon = vlerp(horizonSunset, horizonNoon, tDay);
    
    // Sky Gradient - user wants smoother top-down gradient
    // "天空顶蓝色区域大一点" -> Use smaller power to make gradient rise to zenith color faster
    float gradient = std::pow(y, 0.35f); 
    Vec3 sky = vlerp(horizon, zenith, gradient);
    
    // Sun Disk
    float cosGamma = vdot(viewDir, state.sunDir);
    // Larger sun for visibility
    float sunRadius = 0.04f; // ~2.3 degrees
    // Sharp disk with slight glow
    if (cosGamma > std::cos(sunRadius)) {
        sky = {1.5f, 1.4f, 1.0f}; // Very bright
    } else {
        // Glow
        float glowRadius = 0.1f;
        if (cosGamma > std::cos(glowRadius)) {
            float t = (cosGamma - std::cos(glowRadius)) / (std::cos(sunRadius) - std::cos(glowRadius));
            sky = vadd(sky, vmul(Vec3{1.0f, 0.9f, 0.6f}, t * 0.5f));
        }
    }
    
    // --- Minimalist Procedural Clouds (Planar Projection) ---
    // 1) Mapping: Planar Projection for correct perspective ("Near big, far small")
    // Project viewDir onto a plane at height H.
    // P = viewDir.xz / viewDir.y * H
    
    // Fade out clouds near horizon to avoid aliasing and infinite distance
    // Only draw clouds if we are looking somewhat up
    if(viewDir.y < 0.05f) {
        return sky; 
    }
    
    float cloudHeight = 2.0f; // Virtual cloud plane height
    float projScale = cloudHeight / std::max(0.05f, viewDir.y);
    Vec2 p = {viewDir.x * projScale, viewDir.z * projScale};
    
    // Cloud Animation
    float time = state.timeOfDay; 
    Vec2 windDir = {1.0f, 0.0f};
    float windSpeed = 0.05f; // Faster wind for dynamic feel
    p = v2add(p, {windDir.x * windSpeed * time, windDir.y * windSpeed * time});
    
    // 2) Multi-Octave Noise (Fluffy & Irregular Blocky)
    // Base Octave (Large shapes)
    float scale1 = 0.8f;
    Vec2 p1 = {p.x * scale1, p.y * scale1};
    
    // Domain Warping on Base with FBM (Stronger & Irregular)
    float warpFreq = 1.0f;
    float warpAmp = 0.8f; // Stronger warp
    float wx = fbm({p1.x * warpFreq, p1.y * warpFreq});
    float wy = fbm({p1.x * warpFreq + 5.2f, p1.y * warpFreq + 1.3f});
    p1.x += wx * warpAmp;
    p1.y += wy * warpAmp;
    
    float rnd1 = 0.0f;
    float F1_1 = worley2D(p1, rnd1);
    // Invert Worley to get "Bubbles" (Round)
    float baseNoise = 1.0f - F1_1;
    
    // "Blocky" Edge Erosion
    // Use high frequency FBM to eat away edges for irregularity
    float scale2 = 3.0f;
    Vec2 p2 = {p.x * scale2, p.y * scale2};
    // Rotate to break alignment
    float cosA = 0.96f; float sinA = 0.28f;
    Vec2 p2r = {p2.x * cosA - p2.y * sinA, p2.x * sinA + p2.y * cosA};
    
    float erosionNoise = fbm(p2r); 
    
    // Combine: Base - Erosion
    // If base is 0.8 and erosion is 0.5, result is smaller.
    // The "random noise outside" effect:
    // We want the boundary to be noisy.
    float noiseVal = baseNoise - erosionNoise * 0.3f; // Erode edges
    
    // Add a bit of small detail back in?
    // User wanted "random noise outside ... blocky effect"
    // The erosion does exactly this: it makes the smooth Worley edge jagged.
    
    // 3) Thresholding & Shape
    // Create "Puffs"
    // Smoothstep to cut off low values (gaps) and soften edges
    float coverage = 0.55f; // Threshold (Adjusted for erosion)
    float softness = 0.3f; // Slightly sharper transition for blocky feel
    
    float cloudDensity = smoothstep_custom(coverage, coverage + softness, noiseVal);
    
    // Horizon Fade
    // Fade out density as viewDir.y approaches horizon
    float horizonFade = saturate((viewDir.y - 0.05f) / 0.15f);
    cloudDensity *= horizonFade;
    
    // 4) Thickness & Color
    // Thicker center = Whiter
    float thickness = std::pow(cloudDensity, 1.2f); // Slight curve
    
    Vec3 baseCloudTint = {0.92f, 0.94f, 0.96f};
    Vec3 white = {1.0f, 1.0f, 1.0f};
    Vec3 cloudColor = vlerp(baseCloudTint, white, thickness);
    
    // Silver Lining
    float sunFactor = std::pow(std::max(0.0f, cosGamma), 12.0f);
    float rimStrength = 0.6f;
    cloudColor = vadd(cloudColor, vmul({1.0f, 0.9f, 0.7f}, sunFactor * rimStrength * thickness));
    
    // 5) Alpha
    float alphaMax = 0.95f;
    float alpha = alphaMax * thickness;
    
    // 6) Blend
    sky = vadd(vmul(sky, 1.0f - alpha), vmul(cloudColor, alpha));
    
    return sky;
}

Vec3 ProceduralSky::xyY_to_RGB(float x, float y, float Y) const {
    if (y < 1e-4f) y = 1e-4f;
    float X = (x / y) * Y;
    float Z = ((1.0f - x - y) / y) * Y;
    
    // sRGB D65 Matrix
    float R =  3.2406f*X - 1.5372f*Y - 0.4986f*Z;
    float G = -0.9689f*X + 1.8758f*Y + 0.0415f*Z;
    float B =  0.0557f*X - 0.2040f*Y + 1.0570f*Z;
    
    return Vec3{std::max(0.0f, R), std::max(0.0f, G), std::max(0.0f, B)};
}

Vec3 ProceduralSky::toneMap(Vec3 color) const {
    // Exposure
    color = vmul(color, state.exposure);
    
    // Disabled Reinhard and Gamma to ensure vibrant colors as requested
    // The sky colors are already defined in 0-1 range (LDR)
    // Applying Reinhard squashes bright colors to grey.
    
    return Vec3{saturate(color.x), saturate(color.y), saturate(color.z)};
}

void ProceduralSky::draw(const Vec3& cameraPos) {
    // If night, draw black or very dark
    if (state.sunDir.y <= -0.05f) {
        glClearColor(0.0, 0.0, 0.05, 1.0);
        glClear(GL_COLOR_BUFFER_BIT); // Partial clear if needed, but we draw geometry
        // Just draw a dark box/sphere
        glColor3f(0,0,0.05f);
        // ...
        // But the user said "h<=0 can output near black".
        // Let's proceed to draw the mesh, computeSkyColor will handle it mostly (but might be invalid for Perez).
        // If sun is below horizon, perez might be unstable.
        // Let's just return if night for now, or clamp sunDir.y in computeSkyColor.
    }
    
    glDisable(GL_LIGHTING);
    glDisable(GL_DEPTH_TEST);
    glDepthMask(GL_FALSE);
    
    // Draw a sphere centered at cameraPos
    // Radius doesn't matter much if we clear depth, but let's make it large.
    // User reported "Hole is bigger" with 800. Let's try SMALLER radius (100) and HUGE Far Plane (2000).
    // This ensures it's always well within the frustum.
    float radius = 100.0f;
    // Vec3 center = vadd(cameraPos, Vec3{0, 20.0f, 0}); // Offset center up
    // Fix: Do NOT offset center. Sky should be centered on camera to avoid parallax issues.
    Vec3 center = cameraPos;
    
    int slices = 32;
    int stacks = 16;
    
    // Hemisphere is enough if ground covers bottom, but let's draw full sphere or dome.
    // Since we have terrain, top hemisphere is good.
    
    for(int i=0; i<stacks; ++i) {
        float lat0 = M_PI * (-0.5f + (float)(i) / stacks);
        float z0 = std::sin(lat0);
        float zr0 = std::cos(lat0);
        
        float lat1 = M_PI * (-0.5f + (float)(i+1) / stacks);
        float z1 = std::sin(lat1);
        float zr1 = std::cos(lat1);
        
        // Only draw top half? lat from 0 to PI/2?
        // Let's draw full sphere to be safe.
        // Actually, user ENU: Y is up.
        // So latitude is angle from XZ plane.
        // Sphere coords: y = sin(lat).
        
        glBegin(GL_QUAD_STRIP);
        for(int j=0; j<=slices; ++j) {
            float lng = 2 * M_PI * (float)(j) / slices;
            float x = std::cos(lng);
            float z = std::sin(lng); // In GL, -Z is North.
            
            // Vertex 1
            Vec3 n1 = {x * zr0, z0, z * zr0}; // Normal (local dir)
            Vec3 p1 = vadd(center, vmul(n1, radius));
            
            Vec3 c1 = computeSkyColor(n1);
            c1 = toneMap(c1);
            glColor3f(c1.x, c1.y, c1.z);
            glVertex3f(p1.x, p1.y, p1.z);
            
            // Vertex 2
            Vec3 n2 = {x * zr1, z1, z * zr1};
            Vec3 p2 = vadd(center, vmul(n2, radius));
            
            Vec3 c2 = computeSkyColor(n2);
            c2 = toneMap(c2);
            glColor3f(c2.x, c2.y, c2.z);
            glVertex3f(p2.x, p2.y, p2.z);
        }
        glEnd();
    }
    
    glDepthMask(GL_TRUE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_LIGHTING);
}
