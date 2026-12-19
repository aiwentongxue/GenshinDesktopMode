#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

// Updates often arrive late/early in pairs even when both drawables are
// presented on consecutive refreshes. Estimate the cadence of this map only.
// A pause or a switch to another camera starts a fresh sequence.
class DesktopMapClock {
public:
    void reset() { *this = {}; }
    double tick(double now) {
        if (!std::isfinite(now)) { reset(); return 0; }
        const double raw = now - previous;
        if (!count || raw <= 0 || raw >= .12) {
            reset();
            samples[0] = previous = phase = now;
            count = 1;
            return phase;
        }
        previous = now;
        const auto slot = count % samples.size();
        samples[slot] = now;
        ++count;
        const auto n = std::min(count, samples.size());
        const auto oldest = (count - n) % samples.size();
        // A span is much less sensitive to the arrival time of one frame
        // than a single delta. Ignore outliers once we have a stable rate.
        double measured = (now - samples[oldest]) / double(n - 1);
        if (n < 5 || measured < .002 || measured > .060) {
            interval = 0;
            return phase = now;
        }
        if (!interval || std::abs(measured - interval) > interval * .30) interval = measured;
        else interval += .10 * (measured - interval);
        const double error = now - (phase + interval);
        if (error > 1.35 * interval) return phase = now;
        if (error < -1.35 * interval) return phase += .5 * interval;
        phase += interval + std::clamp(error * .07, -.04 * interval, .04 * interval);
        return phase;
    }
    double period() const { return interval; }

private:
    std::array<double, 13> samples{};
    std::size_t count = 0;
    double previous = 0, phase = 0, interval = 0;
};

// A bounded history of real AppKit positions for an owned map drag. Only
// interpolate *between* delivered samples. Never move beyond the cursor,
// replay an old path after a stop, or smooth a button edge.
class DesktopMapMotion {
    struct Point { double t; float x, y; };
    std::array<Point, 128> samples{};
    std::size_t count = 0;
    double lastSample = 0;

public:
    void reset() { count = 0; lastSample = 0; }
    void push(float x, float y, double time) {
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(time) || time <= 0) {
            reset();
            return;
        }
        if (count) {
            const auto &previous = samples[(count - 1) % samples.size()];
            if (time < previous.t || time - previous.t > .050) reset();
            else if (time == previous.t) --count;
        }
        samples[count++ % samples.size()] = {time, x, y};
    }

    void position(double phase, double interval, float &x, float &y) {
        if (count < 2 || !(interval > 0) || !std::isfinite(phase)) return;
        const auto &newest = samples[(count - 1) % samples.size()];
        if (newest.x != x || newest.y != y || newest.t <= lastSample) return;
        const double delay = std::min(.006, interval * .40);
        double time = std::clamp(phase - delay, newest.t - delay * 2, newest.t);
        if (time <= lastSample || time >= newest.t) {
            lastSample = newest.t;
            return;
        }
        auto n = std::min(count, samples.size());
        for (std::size_t i = 2; i <= n; ++i) {
            const auto &a = samples[(count - i) % samples.size()];
            if (a.t > time) continue;
            const auto &b = samples[(count - i + 1) % samples.size()];
            if (b.t - a.t > std::min(.025, 1.5 * interval)) break;
            const float u = float((time - a.t) / (b.t - a.t));
            x = a.x + u * (b.x - a.x);
            y = a.y + u * (b.y - a.y);
            lastSample = time;
            return;
        }
        lastSample = newest.t;
    }
};
