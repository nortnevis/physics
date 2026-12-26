#pragma once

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
    int id = 0;
    ParticleType type = ParticleType::VOID;
    Vector2 pos = {0, 0};
    Color color = BLACK;
    float density = 0;
    float mass = 0;
    Vector2 velocity = {0.f, 0.f};
};

struct semaphore {
    // TODO: delete copy and move ctors
    semaphore(std::atomic_bool &f) : flag(f) {
        while (flag.exchange(true, std::memory_order::relaxed))
            ;
        std::atomic_thread_fence(std::memory_order::acquire);
    }
    ~semaphore() { flag.store(false, std::memory_order::release); }

  private:
    std::atomic_bool &flag;
};

struct DoubleBuffer {
    // Reader func
    void wait() {
        while (ready_to_swap.load(std::memory_order::relaxed))
            ;
        std::atomic_thread_fence(std::memory_order::acquire);
    }

    // Reader func
    void notify() { ready_to_swap.store(true, std::memory_order::release); }

    semaphore claim_wo_data() { return (appflag); }

    // Writer func
    void try2swap() {
        if (!ready_to_swap.load(std::memory_order::relaxed)) {
            return;
        }
        std::atomic_thread_fence(std::memory_order::acquire);
        if (wo_data.size() > ro_data.size()) {
            std::ranges::copy(wo_data.begin() + ro_data.size(), wo_data.end(), std::back_inserter(ro_data));
        } else if (wo_data.size() < ro_data.size()) {
            ro_data.erase(ro_data.begin() + wo_data.size(), ro_data.end());
        }
        assert(wo_data.size() == ro_data.size());
        std::swap(ro_data, wo_data);
        std::atomic_thread_fence(std::memory_order::release);
        ready_to_swap.store(false, std::memory_order::relaxed);
    }

    // Handler func
    void modify_wo_data() {
        while (ready_to_swap.load(std::memory_order::relaxed))
            ;
        auto guard = claim_wo_data();
        try {
            wo_data.append_range(std::move(to_append));
        } catch (const std::exception &e) {
            auto trace = std::stacktrace::current(0);
            std::println("Exception: {}", e.what());
            std::println("Stack trace:\n{}", std::to_string(trace));
        }
        to_append.clear();
    }

    std::vector<Particle> ro_data{};
    std::vector<Particle> wo_data{};
    std::vector<Particle> to_append{};

  private:
    std::atomic_bool appflag = false;
    std::atomic_bool ready_to_swap = false;
};

namespace global {

inline std::vector<Particle> particles_templates{};
inline DoubleBuffer particles_data{};

} // namespace global

Color get_particle_default_color(ParticleType type) noexcept;

void init_particles();

} // namespace ph
