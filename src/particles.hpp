#pragma once

#include "double_buffer.hpp"

namespace ph {

enum class ParticleType : int {
    VOID = 0,
    DUST,
    _count,
};

std::expected<size_t, std::errc> as_offset(int x, int y) noexcept;
std::expected<size_t, std::errc> as_offset(const Vector2 &pos) noexcept;

// Entity with components
// TODO: what if we implement SoA. We need benchmarks
struct Particle {
    size_t id = 0;
    ParticleType type = ParticleType::VOID;
    Vector2 pos = {0, 0};
    Color color = BLACK;
    float density = 0;
    float mass = 0;
    Vector2 velocity = {0.f, 0.f};
};

namespace global {

inline std::vector<Particle> particles_templates{};
inline DoubleBuffer<Particle> particles_data{};
inline std::atomic<double> processing_time = 0;

} // namespace global

Color get_particle_default_color(ParticleType type) noexcept;

void init_particles();

} // namespace ph
