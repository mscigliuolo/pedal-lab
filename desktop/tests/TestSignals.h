#pragma once
// Generatori di segnale e misure condivisi dai test.
#include <cmath>
#include <random>
#include <vector>

namespace testsig
{
constexpr double pi = 3.14159265358979323846;

inline float dbToGain(double db) { return (float) std::pow(10.0, db / 20.0); }

inline std::vector<float> sine(double freq, double dbfs, double sampleRate, int numSamples)
{
    std::vector<float> v((size_t) numSamples);
    const double a = std::pow(10.0, dbfs / 20.0) * std::sqrt(2.0); // dbfs come RMS
    for (int i = 0; i < numSamples; ++i)
        v[(size_t) i] = (float) (a * std::sin(2.0 * pi * freq * i / sampleRate));
    return v;
}

inline std::vector<float> noise(double dbfsRms, int numSamples, unsigned seed = 42)
{
    std::mt19937 rng(seed);
    std::normal_distribution<float> n(0.0f, dbToGain(dbfsRms));
    std::vector<float> v((size_t) numSamples);
    for (auto& s : v) s = n(rng);
    return v;
}

inline double rmsDb(const float* x, int n)
{
    double acc = 0.0;
    for (int i = 0; i < n; ++i) acc += (double) x[i] * x[i];
    return 10.0 * std::log10(acc / std::max(n, 1) + 1e-300);
}

inline double rmsDb(const std::vector<float>& v, int start, int n) { return rmsDb(v.data() + start, n); }

inline bool allFinite(const float* x, int n)
{
    for (int i = 0; i < n; ++i)
        if (! std::isfinite(x[i])) return false;
    return true;
}
} // namespace testsig
