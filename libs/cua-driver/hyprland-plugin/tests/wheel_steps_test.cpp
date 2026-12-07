#include "wheel_steps.hpp"

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <vector>

namespace {
struct Pointer {
    int v;
    std::vector<std::int32_t> value120, discrete;
    std::vector<std::string_view> events;
    int version() const { return v; }
    void sendAxisSource(int) { events.push_back("source"); }
    void sendAxisValue120(int, std::int32_t n) { value120.push_back(n); events.push_back("value120"); }
    void sendAxisDiscrete(int, std::int32_t n) { discrete.push_back(n); events.push_back("discrete"); }
    void sendAxis(std::uint32_t, int, double) { events.push_back("axis"); }
    void sendFrame() { events.push_back("frame"); }
};

void check(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}
}

int main() {
    using cua::hyprland::send_wheel_steps;

    Pointer v8{8, {}, {}, {}};
    send_wheel_steps(v8, 0, 30);
    send_wheel_steps(v8, 1, -50);
    send_wheel_steps(v8, 0, 0.01);
    check(v8.value120 == std::vector<std::int32_t>{360, -600}, "version 8 sends 120 per click, never zero");
    check(v8.discrete.empty(), "version 8 sends no axis_discrete");

    Pointer v5{5, {}, {}, {}};
    send_wheel_steps(v5, 0, 30);
    send_wheel_steps(v5, 0, -10);
    send_wheel_steps(v5, 0, 4);
    check(v5.discrete == std::vector<std::int32_t>{3, -1}, "versions 5 to 7 send whole clicks, never zero");
    check(v5.value120.empty(), "versions 5 to 7 send no axis_value120");

    Pointer v4{4, {}, {}, {}};
    send_wheel_steps(v4, 0, 30);
    check(v4.value120.empty() && v4.discrete.empty(), "versions before 5 get no click count");

    using cua::hyprland::send_wheel_frame;
    v8.events.clear();
    send_wheel_frame(v8, 0, 0, 1, 30);
    check(v8.events == std::vector<std::string_view>{"source", "value120", "axis", "frame"},
          "version 8 wheel frames carry value120 before the axis");

    v5.events.clear();
    send_wheel_frame(v5, 0, 1, 2, -10);
    check(v5.events == std::vector<std::string_view>{"source", "discrete", "axis", "frame"},
          "versions 5 to 7 wheel frames carry discrete clicks before the axis");
}
