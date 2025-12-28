I will refactor the cloud rendering to address the "squareness", "density", and "perspective" issues by switching to a **Planar Projection** model and enhancing the noise generation.

### 1. Fix Perspective ("Near big, far small")
- **Current**: Spherical (Equirectangular) mapping treats clouds as painted on a sphere at infinity.
- **New**: **Planar Projection**. I will map the view direction to a virtual plane at a specific height.
  - Formula: `uv = viewDir.xz / (viewDir.y + bias)`.
  - This naturally creates perspective: clouds overhead appear large, clouds near the horizon appear smaller and denser.

### 2. Fix Shape ("Too square" & "Too dense")
- **Current**: Single-layer Worley noise with simple warping.
- **New**: **Multi-Octave "Billowy" Noise**.
  - I will layer **2 Octaves of Worley Noise** (Base + Detail).
  - I will invert the Worley distance (`1.0 - F1`) to create "bubbles" or "billows" instead of "cells".
  - I will enhance **Domain Warping** using Value Noise with a coordinate rotation to prevent grid alignment (which causes squareness).
  - I will adjust the `smoothstep` thresholds to create "puffs" with soft edges rather than solid blocks.

### 3. Implementation Details
- **File**: `src/proc/ProceduralSky.cpp`
- **Algorithm**:
  1. Calculate Planar UVs.
  2. Apply Domain Warping (Value Noise).
  3. Sample Worley Octave 1 (Large).
  4. Sample Worley Octave 2 (Small).
  5. Combine: `Noise = Base * 0.7 + Detail * 0.3`.
  6. Threshold: `CloudMask = smoothstep(Threshold, Threshold + Softness, Noise)`.
  7. Fade out clouds near the horizon to avoid aliasing/artifacts.

This approach directly addresses the user's request for "fluffy, round clouds" with correct perspective behavior.