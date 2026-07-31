#pragma once

#include <cstddef>

class FrameTimeSampler {
public:
    static constexpr std::size_t kSampleCount = 300;

    void reset() {
        m_count = 0;
        m_accum = 0.f;
        m_average = 0.f;
        m_ready = false;
    }

    void addSample(float frameTimeMs) {
        if (m_ready) return;
        m_accum += frameTimeMs;
        ++m_count;
        if (m_count >= kSampleCount) {
            m_average = m_accum / static_cast<float>(kSampleCount);
            m_ready = true;
        }
    }

    bool isReady() const { return m_ready; }
    std::size_t count() const { return m_count; }
    float average() const { return m_average; }

private:
    std::size_t m_count = 0;
    float m_accum = 0.f;
    float m_average = 0.f;
    bool m_ready = false;
};

// Una fila del Cuadro 5.1 / 5.2: tiempo base, tiempo con pseudo-batching y
// reduccion porcentual para una densidad de sprites dada.
struct DensityResult {
    float baseMs = -1.f;
    float batchMs = -1.f;

    bool hasBase() const { return baseMs >= 0.f; }
    bool hasBatch() const { return batchMs >= 0.f; }
    bool hasBoth() const { return hasBase() && hasBatch(); }

    float reductionPercent() const {
        return (hasBoth() && baseMs > 0.f) ? (baseMs - batchMs) / baseMs * 100.f : 0.f;
    }
};