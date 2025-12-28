#pragma once
#include "../math/MathUtils.h"
#include <vector>
#include <cmath>

struct SkyState {
    float timeOfDay; // 0-24
    float turbidity;
    float exposure;
    Vec3 sunDir; // In OpenGL coordinates (Y up, -Z North)
    Vec3 sunColor; // Computed based on atmosphere
    Vec3 ambientColor;
};

class ProceduralSky {
public:
    ProceduralSky();
    
    // Update sky state based on time (0-24 hours) and day of year
    void update(float timeOfDay, int dayOfYear = 81);
    
    // Set manual turbidity (overrides time-based)
    void setTurbidity(float t);
    
    // Get current state
    const SkyState& getState() const { return state; }
    
    // Compute sky color for a given view direction (normalized)
    // viewDir should be in OpenGL coordinates
    Vec3 computeSkyColor(Vec3 viewDir) const;

    // Draw the sky (immediate mode for simplicity in this project)
    void draw(const Vec3& cameraPos);

private:
    SkyState state;
    bool manualTurbidity = false;
    float manualTurbidityValue = 2.5f;
    
    // Perez coefficients
    struct PerezCoeffs {
        float A, B, C, D, E;
    };
    PerezCoeffs coeffY, coeffx, coeffy;
    float zenithY, zenithx, zenithy; // Zenith luminance and chromaticity
    
    // Helpers
    float perezFunction(float theta, float gamma, const PerezCoeffs& c) const;
    void calculatePerezCoeffs(float T);
    void calculateZenith(float thetaS, float T);
    Vec3 xyY_to_RGB(float x, float y, float Y) const;
    Vec3 toneMap(Vec3 color) const;
};
