#pragma once
namespace psprecomp { class Runtime; struct AllegrexContext; }
namespace renegade::camera {
// Radians the view turns for one raw mouse count at sensitivity 1 (0.066 degrees,
// a common PC shooter scale: about 5450 counts for a full turn).
inline constexpr float kRadiansPerCount = 0.00115192f;
// Runs inside the original infantry look update (0x0899530C) at 0x08996688, where
// both of its look paths meet: the new pitch and yaw are known, the pitch limit
// and the rotation matrix have not been applied yet. Installed into the generated
// unit by tools/patch_asset_hooks.py.
void infantry_look(psprecomp::Runtime&, psprecomp::AllegrexContext&);
}
