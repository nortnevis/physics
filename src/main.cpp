#include "particles.hpp"
#include "systems/event_handler.hpp"
#include "systems/physics.hpp"
#include "systems/render.hpp"

using namespace ph;

int main(int, char **) {
    try {
        auto &conf = global::config;
        conf.screen_width = 800;
        conf.screen_height = 600;
        conf.update_fps(60);
        conf.grid_params.width = conf.screen_width;
        conf.grid_params.height = conf.screen_height;
        conf.grid_params.total = conf.screen_width * conf.screen_height;
        conf.pixel_scale_factor = 20.0f; // 20.0f;
        conf.spawn_intensivity = 1'000'000;
        std::println("Config:\n\twidth: {}\n\theight: {}\n\tfps: {}\n\ttitle: {}\n\tpixel scale factor: {}",
                     conf.screen_width, conf.screen_height, conf.fps, conf.title, conf.pixel_scale_factor);
        std::println("\taddr: {}", (void *)&conf);
        InitWindow(conf.screen_width, conf.screen_height, conf.title.c_str());
        SetTargetFPS(conf.fps);

        init_particles();
        {
            auto event_loop = std::jthread(event_handling_loop);
            auto physics_loop = std::jthread(gravity_system);
            render_loop();
        } // all jtrhead will join threre
        CloseWindow();
    } catch (const std::system_error &err) {
        std::println("System error {}[{}]: {}.", err.code().value(), err.code().message(), err.what());
    } catch (const std::exception &e) {
        std::println("Exception: {}.", e.what());
    } catch (...) {
        std::println("Unknown exception.");
    }

    return 0;
}
