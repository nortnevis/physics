#pragma once

namespace ph {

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
template <typename T> struct DoubleBuffer {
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
            ro_data.insert(ro_data.end(), wo_data.begin() + ro_data.size(), wo_data.end());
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

    std::vector<T> ro_data{};
    std::vector<T> wo_data{};
    std::vector<T> to_append{};

  private:
    std::atomic_bool appflag = false;
    std::atomic_bool ready_to_swap = false;
};

} // namespace ph
