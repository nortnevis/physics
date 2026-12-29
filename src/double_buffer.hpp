#pragma once

namespace ph {

template <typename T> class alignas(64) DoubleBuffer {
    struct State {
        int8_t rid = 0;
        int8_t wid = 1;
        bool busy = false;

      private:
        int8_t _pad = -1;
    };
    struct ReaderSemaphore {
        std::vector<T> &get_data() { return buffer.m_data[buff_id]; }

        ReaderSemaphore(DoubleBuffer &buffer) : buffer(buffer) {
            State s = buffer.m_state.load(std::memory_order::relaxed);
            State new_s;
            for (;;) {
                new_s = s;
                new_s.busy = true;
                if (buffer.m_state.compare_exchange_strong(s, new_s, std::memory_order::acq_rel,
                                                           std::memory_order::relaxed)) {
                    break;
                }
            }
            buff_id = new_s.rid;
        }
        ~ReaderSemaphore() {
            State s = buffer.m_state.load(std::memory_order::relaxed);
            State new_s;
            for (;;) {
                new_s = s;
                new_s.busy = false;
                if (buffer.m_state.compare_exchange_strong(s, new_s, std::memory_order::acq_rel,
                                                           std::memory_order::relaxed)) {
                    break;
                }
            }
        }

      private:
        DoubleBuffer<T> &buffer;
        int8_t buff_id;
    };
    friend struct ReaderSemaphore;

  public:
    DoubleBuffer() { static_assert(sizeof(State) == 4); }
    DoubleBuffer(const DoubleBuffer &) = delete;
    DoubleBuffer(DoubleBuffer &&) = delete;
    ~DoubleBuffer() = default;

    void reserve(size_t capacity) {
        for (auto &vec : m_data) {
            vec.reserve(capacity);
        }
    }

    ReaderSemaphore borrow_to_read() {
        ReaderSemaphore semaphore(*this);
        return semaphore;
    }

    std::tuple<std::vector<T> &, const std::vector<T> &> borrow_to_write() {
        State s = m_state.load(std::memory_order::relaxed);
        if (need_to_append.load(std::memory_order::relaxed)) {
            std::atomic_thread_fence(std::memory_order::acquire);
            m_data[s.wid].append_range(m_to_append | std::views::as_rvalue);
            need_to_append.store(false, std::memory_order::release);
        }

        State new_s;
        for (;;) {
            new_s = s;
            if (s.busy) [[unlikely]] {
                break;
            }
            std::swap(new_s.rid, new_s.wid);

            if (m_state.compare_exchange_strong(s, new_s, std::memory_order::acq_rel, std::memory_order::relaxed)) {
                break;
            }
        }
        return {m_data[new_s.wid], m_data[new_s.rid]};
    }

    void add(std::vector<T> &&new_data) {
        while (need_to_append.load(std::memory_order::relaxed))
            ;
        std::atomic_thread_fence(std::memory_order::acquire);
        m_to_append.append_range(std::move(new_data));
        need_to_append.store(true, std::memory_order::release);
        return;
    }

  private:
    std::vector<T> m_to_append;
    std::vector<T> m_data[2] = {};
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
