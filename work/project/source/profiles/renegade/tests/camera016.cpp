// Mouse and stick camera paths, without game files.
#include "../host/camera_look.hpp"
#include "../host/control_context009.hpp"
#include "../host/modern_input008.hpp"
#include "../host/test_environment010.hpp"
#include "psprecomp/runtime.hpp"
#include <algorithm>
#include <bit>
#include <cmath>
#include <iostream>
#include <memory>
#include <numbers>
using namespace renegade::input008;
int main() {
    unsigned checks = 0, fail = 0;
    const auto ck = [&](bool ok, const char* why) { ++checks; if (!ok) { ++fail; std::cerr << "FAIL " << why << "\n"; } };
    const auto near = [](float a, float b) { return std::abs(a - b) <= 1e-4f * std::max(1.f, std::abs(b)); };
    renegade::test010::set_environment("RENEGADE_CONTROLS", "modern");
    auto rt = std::make_unique<psprecomp::Runtime>(); auto& m = rt->memory();
    constexpr unsigned actor = 0x08810000, control = 0x08811000, maps = 0x08812000, view = 0x08813000,
        stack = 0x08814000, values = 0x08815000, state = 0x08C28F3C, aim_setting = 0x08C29380, frame_time = 0x08B285A0;
    const auto put = [&](unsigned at, float v) { m.store32(at, std::bit_cast<unsigned>(v)); };
    const auto get = [&](unsigned at) { return std::bit_cast<float>(m.load32(at)); };
    m.store32(actor + 0x5C, control); m.store32(actor + 0x60, view); m.store32(actor + 0x208, 0);
    m.store32(control + 8, maps); m.store32(control + 12, 0); m.store32(state, 2); m.store32(view + 8, 0);
    put(frame_time, 1.f / 60); put(aim_setting, .5f);
    unsigned long long n = 0;
    Config c;
    const auto start = [&] { reset(c); renegade::context009::reset(); n = 0; put(stack + 0x30, 0); put(actor + 0x1FC, .25f); };
    const auto mouse = [&](float dx, float dy) { RawPad r{true, true}; r.mouse_look = true; r.mouse_dx = dx; r.mouse_dy = dy; accept_sample(++n, r); };
    float yaw = 0;
    const auto camera = [&](float yaw_rate = 3.14159265f) {
        psprecomp::AllegrexContext x{}; x.gpr[18] = actor; x.gpr[29] = stack; x.fpr[0] = yaw; x.fpr[21] = yaw_rate;
        renegade::camera::infantry_look(*rt, x); yaw = x.fpr[0]; return get(stack + 0x30); };
    const auto read = [&](unsigned action, unsigned caller, unsigned count) {
        m.store32(maps, count); m.store32(maps + 12, values);
        psprecomp::AllegrexContext x{}; x.gpr[4] = maps; x.gpr[5] = action; x.gpr[16] = control; x.gpr[31] = caller;
        action_getter(*rt, x); return x.fpr[0]; };
    for (unsigned i = 0; i < 28; ++i) put(values + 4 * i, 0);
    const float unit = renegade::camera::kRadiansPerCount;

    start(); mouse(100, 0); camera(); ck(near(yaw, 100 * unit), "counts become an angle");
    camera(); ck(near(yaw, 100 * unit), "motion is used once");
    start(); yaw = 0; mouse(3000, 0); camera(); ck(near(yaw, 3000 * unit), "no speed cap");
    // The same hand motion at 60, 20 and 10 game frames per second.
    for (int per : {1, 3, 6}) { start(); yaw = 0; for (int i = 0; i < 60; ++i) { mouse(7, 0); if (i % per == per - 1) camera(); } ck(near(yaw, 420 * unit), "independent of frame rate"); }
    start(); yaw = 0; mouse(1, 0); camera(); ck(near(yaw, unit), "a single count registers");
    start(); mouse(0, -50); ck(near(camera(), 50 * unit), "mouse up looks up");
    c.mouse_invert_y = true; start(); mouse(0, -50); ck(near(camera(), -50 * unit), "invert mouse"); c.mouse_invert_y = false;
    c.mouse_sensitivity = 2; start(); yaw = 0; mouse(10, 0); camera(); ck(near(yaw, 20 * unit), "sensitivity"); c.mouse_sensitivity = 1;
    c.mouse_smoothing = .1f; start(); yaw = 0; mouse(100, 0); camera(); ck(yaw > 0 && yaw < 50 * unit, "smoothing spreads motion");
    for (int i = 0; i < 120; ++i) { mouse(0, 0); camera(); } ck(near(yaw, 100 * unit), "smoothing keeps the total"); c.mouse_smoothing = 0;
    start(); yaw = 0; m.store32(view + 8, 1); mouse(100, 0); camera(std::numbers::pi_v<float> * .25f); ck(near(yaw, 25 * unit), "aiming view slows the mouse like the stick");
    m.store32(actor + 0x208, 0x1000); put(actor + 0x180, .5f); yaw = 0; mouse(100, 0); camera(std::numbers::pi_v<float> * .25f); ck(near(yaw, 12.5f * unit), "aim look factor");
    m.store32(actor + 0x208, 0); m.store32(view + 8, 0);
    start(); yaw = 0; m.store32(state, 5); mouse(100, 0); camera(); m.store32(state, 2); mouse(0, 0); camera(); ck(yaw == 0, "motion without control is dropped");
    start(); yaw = 0; mouse(0, 0); camera(); for (int i = 0; i < 100; ++i) mouse(20, 0); camera(); ck(yaw <= 20.5f * unit * 88 && yaw < 2000 * unit, "unread motion does not pile up");
    start(); yaw = 0; mouse(50, 0); { RawPad r{true, false}; r.mouse_look = true; accept_sample(++n, r); } camera(); ck(yaw == 0, "focus loss drops motion");
    // View centering.
    start(); camera(); ck(get(actor + 0x1FC) == 1, "centering off keeps the delay full");
    c.view_centering = true; start(); mouse(5, 0); camera(); ck(get(actor + 0x1FC) == .25f, "centering on, no pitch: untouched");
    mouse(0, 5); camera(); ck(get(actor + 0x1FC) == 1, "centering on, pitch restarts the delay"); c.view_centering = false;
    // Stick axes seen by the original code.
    constexpr unsigned foot = 0x08A5F164, vehicle = 0x08A60064, space = 0x08A5EC88;
    start(); mouse(4, -4);
    for (unsigned a = 0; a < 4; ++a) ck(read(a, foot, 28) == 0, "infantry stick axes stay still for the mouse");
    ck(near(read(0, vehicle, 17), .5f) && near(read(1, vehicle, 17), .5f), "vehicle steers with the mouse");
    ck(near(std::pow(1.41f * read(0, space, 18), 3.f), .5f) && near(std::pow(1.41f * read(1, space, 18), 3.f), .5f), "spacecraft steers with the mouse, up is up");
    m.store8(0x08C293C5, 1); ck(near(std::pow(1.41f * read(1, space, 18), 3.f), -.5f), "the profile invert option is cancelled out"); m.store8(0x08C293C5, 0);
    start(); mouse(20, 0); float sum = current().look_x; for (int i = 0; i < 10; ++i) { mouse(0, 0); sum += current().look_x; } ck(near(sum, 2.5f), "fast motion carries over for vehicles");
    start(); RawPad pad{true, true}; pad.rx = 32767; accept_sample(++n, pad);
    ck(read(0, foot, 28) == 1 && read(1, foot, 28) == 0, "full stick");
    ck(near(read(0, space, 18), 1 / 1.41f), "spacecraft right stick");
    ck(read(3, space, 18) == 0, "other spacecraft actions keep the original value");
    pad.rx = 20000; accept_sample(++n, pad); const float half = read(0, foot, 28); ck(half > .2f && half < .45f, "stick is analog and finer near the centre");
    pad.rx = 0; accept_sample(++n, pad); put(values, .3f); ck(near(read(0, space, 18), .3f), "left stick flight kept"); ck(read(1, foot, 28) == 0, "resting stick is exactly zero");
    std::cout << "camera016_checks=" << checks << " failures=" << fail << '\n'; return fail ? 1 : 0;
}
