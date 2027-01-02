#include "../particles.hpp"
#include "event_handler.hpp"

namespace ph {

void event_handling_loop(std::stop_token token) noexcept {
    auto &grid_param = global::config.grid_params;
    auto &templates = global::particles_templates;
    auto &d_buffer = global::particles_data;

    Vector2 prev{0.f, 0.f};
    size_t id = 0;
    std::vector<Particle> to_append;
    to_append.reserve(global::config.spawn_intensivity);
    while (!token.stop_requested()) {
        PollInputEvents();

        if (bool alt = IsKeyDown(KEY_LEFT_ALT); IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
            auto pos = GetMousePosition();
            if (pos.x < 0 || pos.y < 0 || (pos.x == prev.x && pos.y == prev.y)) {
                continue;
            }
            if (pos.x < grid_param.width && pos.y < grid_param.height) {
                // TODO: add mouse scrolling to change magnifier
                for (int i = 0; i < 1 + (alt * (global::config.spawn_intensivity - 1)); ++i) {
                    auto dust = templates[(int)ParticleType::DUST];
                    dust.id = id++;
                    dust.pos = pos;
                    if (alt) {
                        dust.pos.x += rand_float(-5.f, 5.f);
                        dust.pos.y += rand_float(-5.f, 5.f);
                    }
                    to_append.push_back(std::move(dust));
                }
                d_buffer.add(std::move(to_append));
                to_append.clear();
            }
            prev = pos;
        }
        std::this_thread::sleep_for(global::config.target_frame_time * 1s);
    }
    std::println("Stop event handling.");
}

} // namespace ph
