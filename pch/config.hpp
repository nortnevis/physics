#pragma once

#include "utils.hpp"

namespace ph {

struct Config {
  private:
    struct GridParams {
        int width = 800;
        int height = 600;
        int total = width * height;
        int particle_width = 1;
        int particle_height = 1;
    };

  public:
    std::string title = "Physics";
    int screen_width = 800;
    int screen_height = 600;
    int fps = 60;
    double target_frame_time = 1.0 / fps;
    double max_frame_time = 0.25;
    double time_step = target_frame_time / 2.0;
    Mode mode = Mode::CPU;
    GridParams grid_params;
    float pixel_scale_factor = 20.0f;
    int spawn_intensivity = 1'000;

    inline void update_fps(int fps) {
        this->fps = fps;
        this->target_frame_time = 1.0 / fps;
        this->time_step = this->target_frame_time / 2.0;
    }
};

namespace global {

inline Config config{};

} // namespace global

inline void test_assertions() noexcept {
    auto &grid = global::config.grid_params;
    assert(grid.width * grid.height == grid.total);
    assert(grid.width <= global::config.screen_width);
    assert(grid.height <= global::config.screen_height);
}

} // namespace ph
