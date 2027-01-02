#include "../particles.hpp"
#include "render.hpp"
#include <rlgl.h>

namespace ph {

namespace {

static Image canvas_image{};
static Texture2D canvas_texture{};
static size_t particles_num = 0;
static size_t offset_errors = 0;

} // namespace

namespace cpu {

void draw_particles() noexcept {
    static auto &grid_params = global::config.grid_params;
    static auto &d_buffer = global::particles_data;

    // TODO: maybe make a shader?
    auto *pixels = (Color *)canvas_image.data;
    std::fill_n(pixels, canvas_image.width * canvas_image.height, get_particle_default_color(ParticleType::VOID));
    // while (true) {
    const auto &data = d_buffer.borrow_to_read();
    // if (data_holder.seen) {
    // std::this_thread::sleep_for(global::config.target_frame_time * 1s);
    //     continue;
    // }
    // TODO: dangling reference, because seen is not busy
    particles_num = data.size();
    for (const auto &particle : data) {
        auto pixels_offset = as_offset(particle.pos);
        if (!pixels_offset) [[unlikely]] {
            ++offset_errors;
            continue;
        }
        assert(*pixels_offset < (size_t)grid_params.total);
        pixels[*pixels_offset] = particle.color;
    }
    // break;
    // }
    UpdateTexture(canvas_texture, pixels);
    DrawTexture(canvas_texture, 0, 0, WHITE);
}

} // namespace cpu

namespace gpu {

void draw_particles() noexcept { assert(false && "Not implemented yet!"); }

} // namespace gpu

void render_loop() noexcept {

    canvas_image = {
        .data = new Color[global::config.grid_params.total],
        .width = global::config.grid_params.width,
        .height = global::config.grid_params.height,
        .mipmaps = 1,
        .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8,
    };

    Color fill_color = get_particle_default_color(ParticleType::VOID);
    auto *pixels = (Color *)canvas_image.data;
    for (int i = 0; i < global::config.grid_params.total; ++i) {
        pixels[i] = fill_color;
    }

    canvas_texture = LoadTextureFromImage(canvas_image);

    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(WHITE);

        if (global::config.mode == Mode::GPU) {
            gpu::draw_particles();
        } else {
            cpu::draw_particles();
        }

        DrawText(TextFormat("Particles: %i", particles_num), 10, 40, 20, LIME);
        DrawText(TextFormat("Offset errors: %i", offset_errors), 400, 40, 20, LIME);
        ManualDrawFPS();
        ManualEndDrawing(); // apply fix for EndDrawing issue for vcpkg 6.0 version
    }
}

static int64_t current_fps = 0;

void ManualEndDrawing() noexcept {
    static double previous_time = GetTime();

    // flush the render batch data manually
    rlDrawRenderBatchActive();

    // swap the back and front buffers to display the frame
    SwapScreenBuffer();

    // handle frame rate limits
    auto delta = GetTime() - previous_time;
    if (delta < global::config.target_frame_time) {
        WaitTime(std::min(global::config.target_frame_time, global::config.target_frame_time - delta));
    }
    current_fps = std::lround(1.0 / (GetTime() - previous_time));
    previous_time = GetTime();
}

void ManualDrawFPS() noexcept {
    DrawText(TextFormat("%i FPS", current_fps), 10, 10, 20, LIME);
    DrawText("vcpkg 6.0 EndDrawing patch active", 10, 70, 20, DARKBLUE);
}

} // namespace ph
