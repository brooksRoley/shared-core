#pragma once
#include <cmath>
#include <cstdint>
#include <random>

// Seeded generator whose output is the same on every compiler and standard
// library. std::mt19937 is fully specified by the C++ standard, but
// std::uniform_real_distribution and std::normal_distribution are not: the
// same seed can give different numbers under libstdc++ (native) and libc++
// (Emscripten). These helpers build floats from the raw mt19937 words with
// integer arithmetic, so a seed names one game on every platform.
//
// Normal() also calls std::log, std::sqrt and std::cos. Those can differ in
// the last bit between math libraries, so Normal() is stable to about 1e-5,
// not bit-exact. Uniform draws are exact.
class PortableRng {
public:
    PortableRng() : engine(std::random_device{}()) {}
    explicit PortableRng(uint32_t seed) : engine(seed) {}

    // seed == 0 means "unpredictable" (matches Court::Reseed).
    void Seed(uint32_t seed) { engine.seed(seed == 0 ? std::random_device{}() : seed); }

    uint32_t NextU32() { return static_cast<uint32_t>(engine()); }

    // [0, 1): top 24 bits scaled by 2^-24, exactly representable in a float.
    float NextFloat01() { return static_cast<float>(NextU32() >> 8) * (1.0f / 16777216.0f); }

    float Range(float lo, float hi) { return lo + (hi - lo) * NextFloat01(); }

    // Box-Muller; always consumes exactly two draws so the sequence position
    // does not depend on the values drawn.
    float Normal(float mean, float sd) {
        float u1 = 1.0f - NextFloat01();  // (0, 1], keeps log finite
        float u2 = NextFloat01();
        float z = std::sqrt(-2.0f * std::log(u1)) * std::cos(6.28318530717958647692f * u2);
        return mean + sd * z;
    }

private:
    std::mt19937 engine;
};
