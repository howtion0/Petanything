#ifndef DIALOGUE_SESSION_H
#define DIALOGUE_SESSION_H

#include <atomic>
#include <cstdint>

// A button request invalidates pending work immediately, even while a network
// connection is blocking the application task. Odd tokens request a dialogue.
class DialogueSession {
public:
    uint32_t Toggle() { return token_.fetch_add(1) + 1; }
    uint32_t token() const { return token_.load(); }
    bool IsCurrent(uint32_t token) const { return (token & 1U) && token_.load() == token; }
    bool requested() const { return (token_.load() & 1U) != 0; }
    bool Cancel(uint32_t token) {
        return (token & 1U) && token_.compare_exchange_strong(token, token + 1);
    }
    void Cancel() {
        auto token = token_.load();
        while ((token & 1U) && !token_.compare_exchange_weak(token, token + 1)) {
        }
    }

private:
    std::atomic<uint32_t> token_{0};
};

#endif
