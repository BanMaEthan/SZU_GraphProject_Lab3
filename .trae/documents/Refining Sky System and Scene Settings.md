I will implement the following changes to address your feedback:

1. **Modify** **`src/App.cpp`**:

   * **Increase Window Size**: Change from 960x600 to 1280x800 for a larger view.

   * **Increase FOV**: Change Field of View from 60° to 80° to see more of the sky.

   * **Limit Time Range**: Clamp time between 5:00 and 19:00 (Daytime only) in the key controls.

   * **Add Turbidity Control**: Bind keys `T` (increase) and `G` (decrease) to adjust atmospheric turbidity manually.

   * **Pitch Control**: Confirm Up/Down arrow keys for looking up/down (already present, but will ensure it works smoothly).

2. **Modify** **`src/proc/ProceduralSky.h`** **and** **`.cpp`**:

   * **Adjust Brightness & Shadows**:

     * Decrease direct solar intensity (from 1.5 to \~0.8) to fix "too bright" issue.

     * Increase ambient light ratio (from 0.2 to \~0.5) so shadows are not pitch black (max 70% blocking).

   * **Enhance Sun Visibility**: Increase the sun disk radius (alpha) from \~0.26° to \~1.2° (4x larger) so it's clearly visible.

   * **Independent Turbidity**: Modify `update()` logic to respect a manually set turbidity value instead of overwriting it with the time-based curve.

   * **Color Tuning**: Tweak the horizon glow color to ensure the "pale yellow-white" look and ensure the sky gradient (orange-blue) is visible at high turbidity.

3. **Key Bindings Summary**:

   * `[` / `]`: Adjust Time (Day/Night cycle, clamped 5-19).

   * `T` / `G`: Adjust Turbidity (Haze/Fog density).

   * `Up` / `Down`: Look Up/Down.

   * `W`/`A`/`S`/`D`: Move.

