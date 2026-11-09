#include "audio/mouth_envelope.h"
#include "dialogue_session.h"

#include <array>
#include <cassert>
#include <cmath>
#include <thread>

int main() {
    DialogueSession session;
    assert(!session.requested());
    const auto first = session.Toggle();
    assert(session.IsCurrent(first));
    // Simulate a connection/tts-start callback queued before the second press.
    bool recording = false;
    auto late_start = [&]() {
        if (session.IsCurrent(first)) {
            recording = true;
        }
    };
    session.Toggle();
    late_start();
    assert(!recording && !session.requested());

    const auto second = session.Toggle();
    late_start();
    assert(!recording && session.IsCurrent(second));
    assert(!session.Cancel(first));  // Old disconnect must not cancel re-entry.
    assert(session.IsCurrent(second));
    assert(session.Cancel(second));
    assert(!session.IsCurrent(second));
    session.Cancel();
    assert(!session.requested());

    // Button and cancellation callbacks may run concurrently. Requests cannot
    // tear, and cancelled generations must stay stale after later re-entry.
    std::thread buttons([&]() {
        for (int i = 0; i < 10000; ++i) {
            session.Toggle();
        }
    });
    std::thread closes([&]() {
        for (int i = 0; i < 10000; ++i) {
            session.Cancel();
        }
    });
    buttons.join();
    closes.join();
    session.Cancel();
    assert(!session.requested() && !session.IsCurrent(first) && !session.IsCurrent(second));

    MouthEnvelope mouth;
    std::array<int16_t, 480> samples{};
    assert(mouth.Process(samples.data(), samples.size()) == 0.0f);
    samples.fill(50);  // Low-level background noise must not open the mouth.
    assert(mouth.Process(samples.data(), samples.size()) == 0.0f);
    samples.fill(1800);
    const float attack = mouth.Process(samples.data(), samples.size());
    assert(attack > 0.0f && attack < 1.0f);
    assert(mouth.Process(samples.data(), samples.size()) > attack);
    samples.fill(0);
    const float release = mouth.Process(samples.data(), samples.size());
    assert(release > 0.0f);
    for (int i = 0; i < 32; ++i) {
        mouth.Process(samples.data(), samples.size());
    }
    assert(mouth.Process(samples.data(), samples.size()) == 0.0f);
    // INT16_MIN must not overflow; alternating full scale remains bounded.
    for (size_t i = 0; i < samples.size(); ++i) {
        samples[i] = i % 2 ? INT16_MIN : INT16_MAX;
    }
    for (int i = 0; i < 32; ++i) {
        const float level = mouth.Process(samples.data(), samples.size());
        assert(std::isfinite(level) && level >= 0.0f && level <= 1.0f);
    }
    assert(mouth.Reset() == 0.0f);
    assert(mouth.Process(nullptr, 0) == 0.0f);
}
