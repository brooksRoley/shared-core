// PortableRng: the same seed must give the same numbers on every platform.
// The literals below were produced once and are pinned; if one changes, a seed
// no longer names the same game and saved/compared runs break.
#include <cassert>
#include <cmath>
#include <iostream>
#include "PortableRng.h"

static bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }

static void TestRawWordsMatchStandardMt19937() {
    std::cout << "--- Test: raw words are mt19937 ---\n";
    PortableRng r(1);
    const uint32_t want[4] = {1791095845u, 4282876139u, 3093770124u, 4005303368u};
    for (uint32_t w : want) assert(r.NextU32() == w);
}

static void TestUniformGolden() {
    std::cout << "--- Test: uniform golden sequence ---\n";
    PortableRng r(42);
    const float want[8] = {0.374540091f, 0.796542943f, 0.95071429f, 0.183434784f,
                           0.731993914f, 0.779690981f, 0.598658442f, 0.596850157f};
    for (float w : want) assert(r.NextFloat01() == w);  // exact: integer math
}

static void TestRangeGolden() {
    std::cout << "--- Test: range golden sequence ---\n";
    PortableRng r(7);
    const float want[8] = {-1.694767f, -1.09064388f, 1.11967516f, -0.724111319f,
                           -0.246363163f, 1.91289139f, 0.893860579f, -0.177660465f};
    for (float w : want) assert(Near(r.Range(-2.0f, 2.0f), w, 1e-6f));
}

static void TestNormalGolden() {
    std::cout << "--- Test: normal golden sequence ---\n";
    PortableRng r(99);
    const float want[8] = {8.71776962f, 12.8493366f, 9.06598473f, 9.61704731f,
                           13.1676464f, 16.3916054f, 6.28843784f, 8.45947647f};
    for (float w : want) assert(Near(r.Normal(10.0f, 5.0f), w, 1e-4f));  // libm may differ in last bits
}

static void TestBoundsAndMean() {
    std::cout << "--- Test: bounds and mean over 100000 draws ---\n";
    PortableRng r(2024);
    double sum = 0;
    for (int i = 0; i < 100000; ++i) {
        float x = r.NextFloat01();
        assert(x >= 0.0f && x < 1.0f);
        float y = r.Range(-3.0f, 5.0f);
        assert(y >= -3.0f && y < 5.0f);
        sum += x;
    }
    assert(Near(static_cast<float>(sum / 100000.0), 0.5f, 0.01f));
}

static void TestSeedBehaviour() {
    std::cout << "--- Test: same seed repeats, different seed differs, Normal uses two draws ---\n";
    PortableRng a(5), b(5), c(6);
    assert(a.NextU32() == b.NextU32());
    assert(a.NextU32() != c.NextU32() || a.NextU32() != c.NextU32());
    PortableRng n(11), m(11);
    n.Normal(0.0f, 1.0f);
    m.NextU32(); m.NextU32();
    assert(n.NextU32() == m.NextU32());
    PortableRng z(3);
    z.Seed(3);
    PortableRng w(3);
    assert(z.NextU32() == w.NextU32());
}

int main() {
    TestRawWordsMatchStandardMt19937();
    TestUniformGolden();
    TestRangeGolden();
    TestNormalGolden();
    TestBoundsAndMean();
    TestSeedBehaviour();
    std::cout << "=== All RNG Tests Passed ===\n";
    return 0;
}
