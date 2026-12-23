// Direct mouse look for the infantry camera.
//
// The original update integrates a stick: angle += input * frame time * turn rate.
// A mouse reports distance, not speed, so pushing it through that path caps fast
// turns at the full-stick rate and ties the result to the frame rate and the
// weapon's turn speed. Here the counts are added to the angle itself. The game's
// own pitch limit, yaw wrap and rotation matrix follow unchanged.
#include "camera_look.hpp"
#include "control_context009.hpp"
#include "modern_input008.hpp"
#include "psprecomp/runtime.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <numbers>
namespace renegade::camera {
namespace {
// Infantry object fields ($s2) and globals read by 0x0899530C.
constexpr std::uint32_t kControl = 0x5C, kWeaponView = 0x60, kLookFactor = 0x180,
    kCenteringDelay = 0x1FC, kFlags = 0x208, kFlagLookFactor = 0x1000;
constexpr std::uint32_t kGameState = 0x08C28F3C;     // 2 and 3: input is live (0x089739F8)
constexpr std::uint32_t kAimYawSetting = 0x08C29380; // the profile's aim-yaw sensitivity
constexpr std::uint32_t kFrameTime = 0x08B285A0;
}
void infantry_look(psprecomp::Runtime& rt, psprecomp::AllegrexContext& ctx) {
    if (!input008::modern_enabled()) return;
    auto& memory = rt.memory();
    const auto word = [&](std::uint32_t at) { return memory.load32(at); };
    const auto real = [&](std::uint32_t at) { return std::bit_cast<float>(memory.load32(at)); };
    const std::uint32_t actor = ctx.gpr[18], pitch_at = ctx.gpr[29] + 0x30;
    const std::uint32_t control = word(actor + kControl);
    if (control == 0u) return;
    const auto config = input008::config();
    // View centering starts once this delay runs out; the original holds it at 1
    // while there is pitch input.
    const auto hold_centering = [&] { memory.store32(actor + kCenteringDelay, std::bit_cast<std::uint32_t>(1.0f)); };
    if (!config.view_centering) hold_centering();

    const auto counts = input008::take_mouse_look(std::clamp(real(kFrameTime), 0.0f, 0.25f));
    static const bool diagnostics = std::getenv("RENEGADE_LOOK_DIAG") != nullptr;
    if (counts[0] == 0.0f && counts[1] == 0.0f) {
        const auto stick = input008::current();
        if (diagnostics && !stick.mouse && (stick.look_x != 0.0f || stick.look_y != 0.0f))
            std::cerr << "[look] frame=" << input008::frame_number() << " stick=" << stick.look_x << ',' << stick.look_y
                      << " yaw=" << ctx.fpr[0] << " pitch=" << real(pitch_at) << " rate=" << ctx.fpr[21] << "\n";
        return;
    }
    // Motion made while the player has no control is dropped, not saved up.
    if (word(kGameState) - 2u >= 2u) return;
    if (!context009::allow_infantry(word(control + 8u) + word(control + 12u) * 16u)) return;

    float scale = kRadiansPerCount * config.mouse_sensitivity;
    const std::uint32_t view = word(actor + kWeaponView);
    if (view != 0u && word(view + 8u) == 1u) {
        // Aiming view: slow down by the same proportion as this weapon slows the
        // stick. $f21 is its yaw rate; pi * (setting + 0.5) is the unscaled one.
        const float base = std::numbers::pi_v<float> * (real(kAimYawSetting) + 0.5f);
        const float ratio = base > 0.0f ? ctx.fpr[21] / base : 1.0f;
        if (std::isfinite(ratio)) scale *= std::clamp(ratio, 0.05f, 1.0f);
        if (word(actor + kFlags) & kFlagLookFactor) scale *= std::clamp(real(actor + kLookFactor), 0.05f, 1.0f);
    }
    const float yaw = counts[0] * scale;
    const float pitch = -counts[1] * scale * (config.mouse_invert_y ? -1.0f : 1.0f);
    memory.store32(pitch_at, std::bit_cast<std::uint32_t>(real(pitch_at) + pitch));
    ctx.fpr[0] += yaw; // stored as the new yaw by the next original instruction
    if (pitch != 0.0f) hold_centering();
    if (diagnostics) std::cerr << "[look] frame=" << input008::frame_number() << " counts=" << counts[0] << ',' << counts[1]
                               << " yaw=" << ctx.fpr[0] << " pitch=" << real(pitch_at) << " rate=" << ctx.fpr[21] << "\n";
}
}
