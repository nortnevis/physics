#pragma once

namespace ph {

template <typename T> class alignas(64) TripleBuffer {
    struct State {
        int8_t rid = 0;
        int8_t wid = 1;
        int8_t prev_wid = 2;

      private:
        int8_t _pad = -1;
    };

  public:
    TripleBuffer() { static_assert(sizeof(State) == 4); }
    TripleBuffer(const TripleBuffer &) = delete;
    TripleBuffer(TripleBuffer &&) = delete;
    ~TripleBuffer() = default;

    void reserve(size_t capacity) {
        for (auto &vec : m_data) {
            vec.reserve(capacity);
        }
    }

    const std::vector<T> &borrow_to_read() {
        State s = m_state.load(std::memory_order::relaxed);
        State new_s;
        for (;;) {
            new_s = s;
            new_s.rid = s.prev_wid;
            if (m_state.compare_exchange_strong(s, new_s, std::memory_order::acq_rel, std::memory_order::relaxed)) {
                break;
            }
        }
        return m_data[new_s.rid];
    }

    std::tuple<std::vector<T> &, const std::vector<T> &> borrow_to_write() {
        State s = m_state.load(std::memory_order::relaxed);
        if (need_to_append.load(std::memory_order::relaxed)) {
            std::atomic_thread_fence(std::memory_order::acquire);
            {
                std::lock_guard lock(m_mtx);
                m_data[s.wid].append_range(std::move(m_to_append) | std::views::as_rvalue);
                m_to_append.clear();
            }
            need_to_append.store(false, std::memory_order::release);
        }

        State new_s;
        for (;;) {
            new_s = s;
            new_s.wid = 3 - s.wid - s.rid;
            new_s.prev_wid = s.wid;

            if (m_state.compare_exchange_strong(s, new_s, std::memory_order::acq_rel, std::memory_order::relaxed)) {
                break;
            }
        }
        if (m_data[new_s.wid].size() < m_data[new_s.prev_wid].size()) [[unlikely]] {
            auto &dst = m_data[new_s.wid];
            auto &src = m_data[new_s.prev_wid];
            dst.insert(dst.end(), src.begin() + dst.size(), src.end());
        }
        return {m_data[new_s.wid], m_data[new_s.prev_wid]};
    }

    void add(std::vector<T> &&new_data) {
        while (need_to_append.load(std::memory_order::relaxed))
            ;
        std::atomic_thread_fence(std::memory_order::acquire);
        {
            std::lock_guard lock(m_mtx);
            m_to_append.append_range(std::move(new_data) | std::views::as_rvalue);
        }
        need_to_append.store(true, std::memory_order::release);
        return;
    }

  private:
    std::vector<T> m_to_append;
    std::vector<T> m_data[3] = {};
    std::mutex m_mtx;
    alignas(64) std::atomic<State> m_state{};
    alignas(64) std::atomic_bool need_to_append = false;
};

// enum class Tag : int8_t {
//         Free = 0,
//         Reader,
//         Writer,
//         _Count,
//     };
//

} // namespace ph
