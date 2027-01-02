#include "../particles.hpp"
#include "physics.hpp"

namespace ph {

constexpr double _epsilon = 1e-6f;
constexpr Vector2 _g = {0.f, 9.81f};
auto &conf = global::config;

// TODO: make noexcept
void gravity_system(std::stop_token token) {
    try {
        auto &d_buffer = global::particles_data;
        auto prev_time = GetTime();
        double time_accumulator = 0.;
        while (!token.stop_requested()) {
            Vector2 _g_scaled = Vector2Scale(_g, global::config.pixel_scale_factor);
            auto curr_time = GetTime();
            auto delta = curr_time - prev_time;
            prev_time = curr_time;

            if (delta > global::config.max_frame_time) {
                delta = global::config.max_frame_time;
            }

            time_accumulator += delta;
            const auto &dt = global::config.time_step;
            while (time_accumulator >= dt) {
                time_accumulator -= dt;
                auto dv = Vector2Scale(_g_scaled, dt);
                // TODO: add physics of density and overlaying paritles on each other
                // TODO: dissipate kinetic energy through heat
                // TODO: add option to absorb energy from particles to borders
                // TODO: add option to remove borders
                // TODO: add option to loop topology
                auto [write, read] = d_buffer.borrow_to_write();
                for (size_t i = 0; i < write.size(); ++i) {
                    // Update velocity
                    // TODO: move this block of code to another function like apply_force
                    const auto &prev = i < read.size() ? read[i] : write[i];
                    write[i].velocity = Vector2Add(prev.velocity, dv);

                    // Update position
                    auto delta_pos = Vector2Scale(write[i].velocity, dt);
                    auto new_pos = Vector2Add(prev.pos, delta_pos);
                    // TODO: check if we can optimize it by creating loops for every condition block
                    if (new_pos.y >= conf.grid_params.height) [[unlikely]] {
                        write[i].velocity.y = -std::abs(write[i].velocity.y);
                        new_pos.y = 2.0f * conf.grid_params.height - new_pos.y;
                    } else if (new_pos.y <= _epsilon) [[unlikely]] {
                        write[i].velocity.y = std::abs(write[i].velocity.y);
                        new_pos.y = 2.0f * _epsilon - new_pos.y;
                    }

                    if (new_pos.x >= conf.grid_params.width) [[unlikely]] {
                        write[i].velocity.x = -std::abs(write[i].velocity.x);
                        new_pos.x = 2.0f * conf.grid_params.width - new_pos.x;
                    } else if (new_pos.x <= _epsilon) [[unlikely]] {
                        write[i].velocity.x = std::abs(write[i].velocity.x);
                        new_pos.x = 2.0f * _epsilon - new_pos.x;
                    }

                    // Commit new position
                    write[i].pos = new_pos;
                }
            }
        }
    } catch (const std::exception &e) {
        std::println("Exception in gravity_system: {}", e.what());
    } catch (...) {
        std::println("Unknown exception in gravity_system");
    }
}

} // namespace ph
