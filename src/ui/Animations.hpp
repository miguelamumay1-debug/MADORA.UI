#pragma once
#include <algorithm>
#include <cmath>

namespace madora {

inline float clamp01(float v) {
    return std::max(0.0f, std::min(1.0f, v));
}

inline float easeOutCubic(float t) {
    t = clamp01(t);
    float inv = 1.0f - t;
    return 1.0f - inv * inv * inv;
}

inline float easeInOutCubic(float t) {
    t = clamp01(t);
    return t < 0.5f ? 4.0f * t * t * t : 1.0f - std::pow(-2.0f * t + 2.0f, 3.0f) * 0.5f;
}

inline float easeOutBack(float t) {
    t = clamp01(t);
    const float c1 = 1.70158f;
    const float c3 = c1 + 1.0f;
    float p = t - 1.0f;
    return 1.0f + c3 * p * p * p + c1 * p * p;
}

struct AnimValue {
    float current = 0.0f;
    float target = 0.0f;
    float speed = 12.0f;

    void snap(float v) { current = target = v; }

    void update(float dt) {
        float diff = target - current;
        if (std::fabs(diff) < 0.0005f) {
            current = target;
            return;
        }
        current += diff * std::min(1.0f, speed * dt);
    }
};

struct PopupTransition {
    float progress = 0.0f; // 0..1
    bool active = false;
    bool closing = false;
    float duration = 0.18f;

    void open() {
        active = true;
        closing = false;
        progress = 0.0f;
    }

    void close() {
        closing = true;
    }

    void update(float dt) {
        if (!active) return;
        float step = dt / duration;
        if (!closing) {
            progress = clamp01(progress + step);
        } else {
            progress = clamp01(progress - step);
            if (progress <= 0.0f) {
                active = false;
                closing = false;
            }
        }
    }

    float scale() const {
        return 0.985f + 0.015f * easeOutCubic(progress);
    }

    float lift() const { return (1.0f - easeOutCubic(progress)) * 8.0f; }

    float alpha() const {
        return easeOutCubic(progress);
    }
};

} // namespace madora
