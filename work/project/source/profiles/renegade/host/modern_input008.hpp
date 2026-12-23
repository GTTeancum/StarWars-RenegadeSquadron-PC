#pragma once
#include <array>
#include <cstdint>
#include <optional>
namespace psprecomp { class Runtime; struct AllegrexContext; }
namespace renegade::input008 {
// SDL semantic button order, not device-specific joystick indices.
enum Button: unsigned { A=0,B=1,X=2,Y=3,Back=4,Guide=5,Start=6,
 LeftStick=7,RightStick=8,LeftShoulder=9,RightShoulder=10,
 Up=11,Down=12,Left=13,Right=14 };
constexpr std::uint32_t bit(Button b){return 1u<<b;}
struct RawPad {
 bool connected{},enabled{};
 std::int16_t lx{},ly{},rx{},ry{},lt{},rt{};
 std::uint32_t buttons{};
 // Keyboard/mouse sample: raw mouse counts since the previous sample.
 bool mouse_look{}; float mouse_dx{},mouse_dy{};
 bool activity{}; // any key, button or motion this frame (device takeover)
};
struct Config {
 float left_deadzone=7849.f/32767.f,right_deadzone=8689.f/32767.f;
 float look_x=1.f,look_y=1.f,curve=1.5f,trigger_threshold=30.f/255.f;
 bool invert_y{};
 float mouse_sensitivity=1.f; bool mouse_invert_y{};
 // Seconds over which mouse look is spread out; 0 applies the raw motion at once.
 float mouse_smoothing=0.f;
 // The PSP camera re-levels the infantry view after a moment without look
 // input. Off on PC: the player aims with a mouse or a right stick.
 bool view_centering{};
 // Sprint (left stick click / Left Shift): a press starts sprinting and it
 // stays on until pressed again or the player stops moving. False: hold.
 bool sprint_toggle{true};
};
struct Frame {
 bool active{},enabled{};
 bool mouse{}; // the mouse looks: the infantry camera takes its counts directly
 float move_x{},move_y{},look_x{},look_y{},left_trigger{},right_trigger{};
 std::uint32_t buttons{};
};
Config config_from_environment();
bool modern_enabled();
Frame normalize(const RawPad&,const Config&);
RawPad live_gamepad(); // production SDL high-level game-controller sampler
RawPad live_keyboard_mouse(); // keyboard/mouse reduced to the same pad model
bool keyboard_mouse_active(); // last input came from the keyboard or mouse
void frame_tick(std::uint64_t vblank);
Frame current();
std::array<float,2> take_mouse_look(float seconds); // raw counts (right, down) not yet used by the camera
bool sprint_active(); // sprint as the game should see it (toggle or held)
float trigger_threshold();
std::uint64_t frame_number();
bool pending_action(unsigned action); // consume a per-action, latched rising edge
void quarantine_held_actions009(); // input ownership transition, no guest state writes
void reset();
void reset(const Config&); // deterministic test config
Config config();
void set_config(const Config&); // settings menu: sensitivity/deadzones/invert, no state reset
void accept_sample(std::uint64_t,const RawPad&); // same path for live/diagnostic/test input
void action_getter(psprecomp::Runtime&,psprecomp::AllegrexContext&);
}
namespace renegade {void install_control_bridge008(psprecomp::Runtime&);}
