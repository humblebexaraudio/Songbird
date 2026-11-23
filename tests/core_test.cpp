// Songbird DSP tests: synthetic sung vowels, pitch accuracy, key learning,
// formant preservation, exact latency, bypass paths and stability.
#include "../Source/SongbirdDSP.h"

#include <chrono>
#include <cstdio>
#include <functional>
#include <random>
#include <string>

using namespace songbird;

static int failures = 0, passes = 0;
static void check (bool ok, const std::string& what)
{
    std::printf ("  [%s] %s\n", ok ? "PASS" : "FAIL", what.c_str());
    ok ? ++passes : ++failures;
}

//==============================================================================
// A sung "ah": band-limited harmonic source with jitter-free glottal roll-off, through three formants.
struct Vowel
{
    double fs; double phase = 0.0;
    Biquad f1, f2, f3, lp;
    explicit Vowel (double sr, double F1 = 700, double F2 = 1220, double F3 = 2600) : fs (sr)
    {
        f1.peak (fs, F1, 5.0, 16.0);
        f2.peak (fs, F2, 6.0, 13.0);
        f3.peak (fs, F3, 8.0, 10.0);
        lp.lowpass (fs, 5000.0, 0.707);
    }
    float next (double hz, float amp)
    {
        if (hz <= 0.0) { return lp.process (f3.process (f2.process (f1.process (0.0f)))); }
        phase += 2.0 * kPi * hz / fs;
        if (phase > 2.0 * kPi) phase -= 2.0 * kPi;
        const int K = std::max (1, (int) (0.45 * fs / hz));
        double s = 0.0;
        for (int k = 1; k <= K; ++k) s += std::sin (k * phase) / std::pow ((double) k, 1.1);
        float x = (float) (s * 0.08 * amp);
        return lp.process (f3.process (f2.process (f1.process (x))));
    }
};

static std::vector<float> sing (double fs, double seconds, const std::function<double (double)>& hzAt, float amp = 1.0f)
{
    Vowel v (fs);
    std::vector<float> x ((size_t) (seconds * fs));
    for (size_t i = 0; i < x.size(); ++i) x[i] = v.next (hzAt ((double) i / fs), amp);
    return x;
}

// Independent pitch measurement: normalised autocorrelation around an expected frequency.
static double measureHz (const std::vector<float>& x, size_t start, size_t len, double fs, double expect)
{
    const int lo = (int) std::floor (fs / (expect * 1.2)), hi = (int) std::ceil (fs / (expect / 1.2));
    if (start + len + (size_t) hi + 2 > x.size()) return 0.0;
    std::vector<double> r ((size_t) hi + 2, 0.0);
    for (int lag = lo - 1; lag <= hi + 1; ++lag)
    {
        double s = 0, e1 = 0, e2 = 0;
        for (size_t j = 0; j < len; ++j)
        {
            const double a = x[start + j], b = x[start + j + (size_t) lag];
            s += a * b; e1 += a * a; e2 += b * b;
        }
        r[(size_t) lag] = s / std::sqrt (e1 * e2 + 1e-30);
    }
    int best = lo;
    for (int lag = lo; lag <= hi; ++lag) if (r[(size_t) lag] > r[(size_t) best]) best = lag;
    const double a = r[(size_t) best - 1], b = r[(size_t) best], c = r[(size_t) best + 1];
    const double den = a - 2 * b + c;
    const double off = std::abs (den) > 1e-12 ? 0.5 * (a - c) / den : 0.0;
    return fs / (best + off);
}

static double cents (double hz, double ref) { return 1200.0 * std::log2 (hz / ref); }

static std::vector<float> runEngine (Engine& e, const std::vector<float>& in, std::vector<float>* right = nullptr, int block = 256)
{
    std::vector<float> L (in.size()), R (in.size());
    for (size_t pos = 0; pos < in.size(); pos += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, in.size() - pos);
        const float* ip[1] = { in.data() + pos };
        float* op[2] = { L.data() + pos, R.data() + pos };
        e.process (ip, 1, op, 2, n);
    }
    if (right) *right = R;
    return L;
}

static Params tuneOnly (float correction, int key = 0, int scale = Chromatic)
{
    Params p;
    p.correction = correction; p.humanize = 0.0f; p.vibrato = 0.0f;
    p.key = key; p.scale = scale;
    p.voiceOn = false; p.stageOn = false;
    return p;
}

// Measures the output pitch every 50 ms between t0 and t1 (seconds of *input* time).
struct Track { double maxAbs = 0, meanAbs = 0; int n = 0; };
static Track trackError (const std::vector<float>& y, double fs, int latency, double t0, double t1,
                         const std::function<double (double)>& expectHz, const std::function<double (double)>& refHz)
{
    Track tr;
    const size_t win = (size_t) (0.04 * fs);
    for (double t = t0; t < t1; t += 0.05)
    {
        const size_t start = (size_t) (t * fs) + (size_t) latency;
        const double hz = measureHz (y, start, win, fs, expectHz (t));
        if (hz <= 0) continue;
        const double c = std::abs (cents (hz, refHz (t)));
        tr.maxAbs = std::max (tr.maxAbs, c);
        tr.meanAbs += c; ++tr.n;
    }
    if (tr.n) tr.meanAbs /= tr.n;
    return tr;
}

//==============================================================================
static void testQuantize()
{
    std::printf ("Scale quantizer\n");
    const uint16_t cmaj = scaleMask (0, Major);
    check (quantizeNote (66.2f, cmaj, -1) == 67, "C major: F# +20c snaps to G");
    check (quantizeNote (65.8f, cmaj, -1) == 65, "C major: F# -20c snaps to F");
    check (quantizeNote (60.55f, 0xFFF, 60) == 60, "hysteresis holds C at +55c");
    check (quantizeNote (60.7f, 0xFFF, 60) == 61, "but moves to C# at +70c");
    const uint16_t aminp = scaleMask (9, MinorPentatonic);
    check (noteAllowed (69, aminp) && noteAllowed (72, aminp) && ! noteAllowed (71, aminp), "A minor pentatonic mask");
}

static void testCorrection (double fs)
{
    std::printf ("Pitch correction at %.0f Hz\n", fs);
    const double base = 220.0;
    auto hz = [&] (double t) { return base * std::pow (2.0, (35.0 + 10.0 * std::sin (2 * kPi * 0.7 * t)) / 1200.0); };
    auto in = sing (fs, 3.0, hz);

    {
        Engine e; e.prepare (fs, 1); e.setParams (tuneOnly (1.0f)); e.reset();
        auto y = runEngine (e, in);
        auto tr = trackError (y, fs, e.latencySamples(), 0.4, 2.8, hz, [&] (double) { return base; });
        char b[160]; std::snprintf (b, sizeof b, "Correction 100%%: +25..45c sharp A3 lands on A3 (max %.1fc, mean %.1fc)", tr.maxAbs, tr.meanAbs);
        check (tr.n > 30 && tr.maxAbs < 8.0 && tr.meanAbs < 4.0, b);
    }
    {
        Engine e; e.prepare (fs, 1); e.setParams (tuneOnly (0.6f)); e.reset();
        auto y = runEngine (e, in);
        auto tr = trackError (y, fs, e.latencySamples(), 0.6, 2.8, hz, [&] (double) { return base; });
        char b[160]; std::snprintf (b, sizeof b, "Correction 60%%: lands within a few cents (max %.1fc, mean %.1fc)", tr.maxAbs, tr.meanAbs);
        check (tr.n > 30 && tr.maxAbs < 12.0 && tr.meanAbs < 6.0, b);
    }
    {
        Engine e; e.prepare (fs, 1); e.setParams (tuneOnly (0.0f)); e.reset();
        auto y = runEngine (e, in);
        auto tr = trackError (y, fs, e.latencySamples(), 0.4, 2.8, hz, hz);
        char b[160]; std::snprintf (b, sizeof b, "Correction 0%%: pitch untouched (max %.1fc from input)", tr.maxAbs);
        check (tr.n > 30 && tr.maxAbs < 3.0, b);
    }
}

static void testScale()
{
    std::printf ("Key and scale\n");
    const double fs = 48000.0;
    auto hz = [] (double) { return 440.0 * std::pow (2.0, (66.2 - 69.0) / 12.0); };   // F# +20c
    auto in = sing (fs, 2.0, hz);
    Engine e; e.prepare (fs, 1); e.setParams (tuneOnly (1.0f, 0, Major)); e.reset();
    auto y = runEngine (e, in);
    const double g = 440.0 * std::pow (2.0, (67.0 - 69.0) / 12.0);
    auto tr = trackError (y, fs, e.latencySamples(), 0.4, 1.8, [&] (double) { return g; }, [&] (double) { return g; });
    char b[160]; std::snprintf (b, sizeof b, "C major: a sung F# +20c comes out as G (max %.1fc)", tr.maxAbs);
    check (tr.n > 20 && tr.maxAbs < 8.0, b);
}

static void testRanges()
{
    std::printf ("Voice ranges\n");
    const double fs = 44100.0;
    for (double base : { 92.5, 146.83, 329.63, 659.26 })
    {
        auto hz = [&] (double) { return base * std::pow (2.0, -30.0 / 1200.0); };
        auto in = sing (fs, 2.0, hz);
        Engine e; e.prepare (fs, 1); e.setParams (tuneOnly (1.0f)); e.reset();
        auto y = runEngine (e, in);
        auto tr = trackError (y, fs, e.latencySamples(), 0.4, 1.8, [&] (double) { return base; }, [&] (double) { return base; });
        char b[160]; std::snprintf (b, sizeof b, "%.0f Hz sung 30c flat is corrected (max %.1fc)", base, tr.maxAbs);
        check (tr.n > 20 && tr.maxAbs < 8.0, b);
    }
}

static void testVibrato()
{
    std::printf ("Vibrato\n");
    const double fs = 48000.0, base = 261.63;
    auto in = sing (fs, 3.0, [&] (double) { return base; });
    for (float vib : { 0.0f, 1.0f })
    {
        Params p = tuneOnly (1.0f); p.vibrato = vib;
        Engine e; e.prepare (fs, 1); e.setParams (p); e.reset();
        auto y = runEngine (e, in);
        std::vector<double> dev;
        for (double t = 1.2; t < 2.8; t += 0.01)
        {
            const double h = measureHz (y, (size_t) (t * fs) + (size_t) e.latencySamples(), (size_t) (0.02 * fs), fs, base);
            dev.push_back (cents (h, base));
        }
        double mean = 0; for (double d : dev) mean += d; mean /= dev.size();
        double var = 0; int zc = 0;
        for (size_t i = 0; i < dev.size(); ++i)
        {
            var += (dev[i] - mean) * (dev[i] - mean);
            if (i && (dev[i] - mean) * (dev[i - 1] - mean) < 0) ++zc;
        }
        const double sd = std::sqrt (var / dev.size()), rate = zc / 2.0 / 1.6;
        char b[160];
        if (vib == 0.0f)
        {
            std::snprintf (b, sizeof b, "Vibrato 0%%: held note stays steady (sd %.1fc)", sd);
            check (sd < 3.0, b);
        }
        else
        {
            std::snprintf (b, sizeof b, "Vibrato 100%%: adds about +-38c at %.1f Hz (sd %.1fc)", rate, sd);
            check (sd > 18.0 && sd < 35.0 && rate > 4.5 && rate < 6.5, b);
        }
    }
}

static double centroid (const std::vector<float>& x, size_t start, size_t len, double fs)
{
    double num = 0, den = 0;
    for (double f = 300; f <= 4000; f += 5)
    {
        double re = 0, im = 0;
        for (size_t j = 0; j < len; ++j)
        {
            const double w = 0.5 - 0.5 * std::cos (2 * kPi * j / (len - 1));
            const double ph = 2 * kPi * f * j / fs;
            re += x[start + j] * w * std::cos (ph); im += x[start + j] * w * std::sin (ph);
        }
        const double pw = re * re + im * im;
        num += f * pw; den += pw;
    }
    return num / den;
}

static void testFormants()
{
    std::printf ("Formants\n");
    const double fs = 44100.0, base = 150.0;
    auto in = sing (fs, 1.5, [&] (double) { return base; });
    PitchDetector det; det.prepare (fs);
    Psola ps; ps.prepare (fs, 1);
    const double ratio = std::pow (2.0, 3.0 / 12.0);
    std::vector<float> y (in.size());
    for (size_t i = 0; i < in.size(); ++i)
    {
        if (det.push (in[i])) ps.setAnalysis (det.voiced() ? det.period() : fs / 200.0, det.voiced() ? ratio : 1.0);
        float s = in[i], d = 0;
        ps.processFrame (&s, &d);
        y[i] = s;
    }
    const size_t len = 8192, at = (size_t) (0.6 * fs);
    const double hz = measureHz (y, at + (size_t) ps.latencySamples(), 2048, fs, base * ratio);
    const double cin = centroid (in, at, len, fs), cout = centroid (y, at + (size_t) ps.latencySamples(), len, fs);
    char b[200];
    std::snprintf (b, sizeof b, "+3 semitones: pitch %.1f Hz (want %.1f)", hz, base * ratio);
    check (std::abs (cents (hz, base * ratio)) < 5.0, b);
    std::snprintf (b, sizeof b, "+3 semitones keeps the vowel: centroid %.0f -> %.0f Hz (resampling would give %.0f)", cin, cout, cin * ratio);
    check (std::abs (cout / cin - 1.0) < 0.06, b);
}

static void testLatencyAndBypass()
{
    std::printf ("Latency and bypass\n");
    const double fs = 48000.0;
    std::mt19937 rng (7);
    std::normal_distribution<float> nd (0.0f, 0.1f);
    std::vector<float> in (48000);
    for (auto& v : in) v = nd (rng);

    Params p; p.tuneOn = p.voiceOn = p.stageOn = false;
    Engine e; e.prepare (fs, 1); e.setParams (p); e.reset();
    std::vector<float> R;
    auto L = runEngine (e, in, &R, 97);
    const int lat = e.latencySamples();
    bool exact = true;
    for (size_t i = 0; i < in.size(); ++i)
    {
        const float want = i >= (size_t) lat ? in[i - (size_t) lat] : 0.0f;
        if (L[i] != want || R[i] != want) { exact = false; break; }
    }
    char b[160]; std::snprintf (b, sizeof b, "All sections off: output is the input delayed by exactly %d samples (%.1f ms), bit for bit", lat, 1000.0 * lat / fs);
    check (exact, b);

    // Noise (breaths, S sounds) through the tuner keeps its level.
    Engine e2; e2.prepare (fs, 1); e2.setParams (tuneOnly (1.0f)); e2.reset();
    auto y = runEngine (e2, in);
    double ei = 0, eo = 0;
    for (size_t i = 10000; i < 40000; ++i) { ei += in[i - (size_t) lat] * in[i - (size_t) lat]; eo += y[i] * y[i]; }
    const double db = 10 * std::log10 (eo / ei);
    std::snprintf (b, sizeof b, "Breath noise passes through the tuner at the same level (%.2f dB)", db);
    check (std::abs (db) < 1.0, b);

    // Silence in = silence out, everything on.
    Params all; all.vibrato = 1; all.doubler = 1; all.space = 1; all.smooth = 1;
    Engine e3; e3.prepare (fs, 1); e3.setParams (all); e3.reset();
    std::vector<float> z (48000, 0.0f);
    auto zy = runEngine (e3, z, &R);
    bool silent = true;
    for (size_t i = 0; i < z.size(); ++i) if (zy[i] != 0.0f || R[i] != 0.0f) { silent = false; break; }
    check (silent, "Silence in gives exact silence out with every section on");
}

static void testStage()
{
    std::printf ("Stage (doubler and plate)\n");
    const double fs = 48000.0;
    auto in = sing (fs, 2.0, [] (double t) { return t < 1.0 ? 220.0 : 0.0; });
    for (bool on : { false, true })
    {
        Params p = tuneOnly (0.6f); p.stageOn = on; p.doubler = 1.0f; p.space = 0.6f;
        Engine e; e.prepare (fs, 1); e.setParams (p); e.reset();
        std::vector<float> R;
        auto L = runEngine (e, in, &R);
        double sl = 0, sr = 0, slr = 0, tail = 0;
        for (size_t i = 0; i < L.size(); ++i) { sl += L[i] * L[i]; sr += R[i] * R[i]; slr += L[i] * R[i]; }
        for (size_t i = (size_t) (1.3 * fs); i < (size_t) (1.6 * fs); ++i) tail += L[i] * L[i];
        const double corr = slr / std::sqrt (sl * sr + 1e-30);
        char b[160];
        if (! on)
        {
            bool same = true; for (size_t i = 0; i < L.size(); ++i) if (L[i] != R[i]) { same = false; break; }
            check (same, "Stage off: mono vocal stays dead centre (L = R)");
        }
        else
        {
            std::snprintf (b, sizeof b, "Doubler widens the vocal (L/R correlation %.3f)", corr);
            check (corr < 0.995, b);
            check (tail > 1e-4, "Plate leaves a tail after the note ends");
        }
    }
}

static void testLearn()
{
    std::printf ("Learn key\n");
    const double fs = 44100.0;
    struct Case { const char* name; std::vector<int> notes; int key; int scale; };
    std::vector<Case> cases = {
        { "Eb major", { 63, 67, 70, 68, 67, 65, 63, 62, 63, 65, 67, 70, 72, 70, 67, 63, 58, 63, 67, 65, 63 }, 3, Major },
        { "A minor", { 57, 60, 64, 62, 60, 59, 57, 55, 57, 64, 65, 64, 62, 60, 59, 57, 64, 57 }, 9, Minor },
        { "G major", { 67, 71, 74, 72, 71, 69, 67, 66, 67, 69, 71, 74, 76, 74, 71, 67, 62, 67 }, 7, Major },
        { "F# minor", { 66, 69, 73, 71, 69, 68, 66, 64, 66, 73, 74, 73, 71, 69, 68, 66, 61, 66 }, 6, Minor },
    };
    std::mt19937 rng (3);
    std::uniform_real_distribution<double> off (-22.0, 22.0);
    for (auto& c : cases)
    {
        std::vector<double> centsOff;
        for (size_t i = 0; i < c.notes.size(); ++i) centsOff.push_back (off (rng));
        const double noteLen = 0.32;
        auto in = sing (fs, noteLen * c.notes.size() * 2, [&] (double t) {
            const size_t k = (size_t) (t / noteLen) % c.notes.size();
            const double ph = std::fmod (t, noteLen);
            if (ph > noteLen - 0.04) return 0.0;               // short gap between notes
            const bool tonic = (c.notes[k] - c.key) % 12 == 0;
            (void) tonic;
            return 440.0 * std::pow (2.0, (c.notes[k] - 69 + centsOff[k] / 100.0) / 12.0);
        });
        Engine e; e.prepare (fs, 1); e.setParams (tuneOnly (0.6f)); e.reset();
        e.requestLearn (true);
        runEngine (e, in);
        e.requestLearn (false);
        std::vector<float> tiny (64, 0.0f);
        runEngine (e, tiny);
        KeyLearner::Result r;
        const bool got = e.takeLearnResult (r);
        char b[160];
        std::snprintf (b, sizeof b, "%s melody (notes up to 22c off) -> %s %s", c.name, noteName (r.key), scaleName (r.scale));
        check (got && r.ok && r.key == c.key && r.scale == c.scale, b);
    }
    // Too little singing: Learn refuses rather than guessing.
    Engine e; e.prepare (fs, 1); e.setParams (tuneOnly (0.6f)); e.reset();
    e.requestLearn (true);
    runEngine (e, sing (fs, 1.0, [] (double) { return 220.0; }));
    e.requestLearn (false);
    std::vector<float> tiny (64, 0.0f);
    runEngine (e, tiny);
    KeyLearner::Result r;
    check (e.takeLearnResult (r) && ! r.ok, "Under 3 s of singing: Learn reports no result and leaves the key alone");
}

static void testStability()
{
    std::printf ("Stability\n");
    std::mt19937 rng (11);
    std::uniform_real_distribution<float> ud (-1.0f, 1.0f);
    bool allOk = true;
    for (double fs : { 22050.0, 44100.0, 48000.0, 88200.0, 96000.0, 192000.0 })
    {
        const size_t n = (size_t) (fs * 1.5);
        std::vector<float> in (n);
        Vowel v (fs);
        for (size_t i = 0; i < n; ++i)
        {
            const double t = (double) i / fs;
            if (t < 0.5) in[i] = v.next (80.0 * std::pow (12.0, t / 0.5), 4.0f);     // fast glide 80 Hz -> 960 Hz, hot
            else if (t < 0.8) in[i] = ud (rng);                                        // full-scale noise
            else if (t < 1.1) in[i] = std::fmod (t * 110.0, 1.0) < 0.5 ? 1.0f : -1.0f; // full-scale square
            else in[i] = 0.0f;
        }
        for (int scale = 0; scale < NumScales; ++scale)
        {
            Params p; p.correction = 1; p.humanize = 1; p.vibrato = 1; p.smooth = 1; p.warmth = 1; p.presence = 1;
            p.air = 1; p.doubler = 1; p.space = 1; p.outputDb = 24; p.scale = scale; p.key = scale * 2;
            Engine e; e.prepare (fs, 1); e.setParams (p); e.reset();
            std::vector<float> R;
            auto L = runEngine (e, in, &R, 1 + scale * 211);
            for (size_t i = 0; i < n; ++i)
                if (! std::isfinite (L[i]) || ! std::isfinite (R[i]) || std::abs (L[i]) > 200.0f || std::abs (R[i]) > 200.0f)
                { allOk = false; break; }
        }
    }
    check (allOk, "22.05-192 kHz, every scale, every knob at maximum, glides, noise and square waves: finite and bounded");

    // Stereo input path.
    const double fs = 48000.0;
    auto a = sing (fs, 1.0, [] (double) { return 200.0; });
    Engine e; e.prepare (fs, 2); e.setParams (tuneOnly (1.0f)); e.reset();
    std::vector<float> L (a.size()), R (a.size());
    const float* ip[2] = { a.data(), a.data() };
    float* op[2] = { L.data(), R.data() };
    e.process (ip, 2, op, 2, (int) a.size());
    bool fin = true; for (size_t i = 0; i < a.size(); ++i) if (! std::isfinite (L[i]) || L[i] != R[i]) { fin = false; break; }
    check (fin, "Stereo input: both channels get identical correction");
}


static void testHumanizeAndJoins()
{
    std::printf ("Humanize and note changes\n");
    const double fs = 48000.0, base = 196.0;
    auto hz = [&] (double t) { return base * std::pow (2.0, (15.0 + 20.0 * std::sin (2 * kPi * 2.0 * t)) / 1200.0); };
    auto in = sing (fs, 3.0, hz);
    double sd[2] {};
    for (int h = 0; h < 2; ++h)
    {
        Params p = tuneOnly (0.7f); p.humanize = (float) h;
        Engine e; e.prepare (fs, 1); e.setParams (p); e.reset();
        auto y = runEngine (e, in);
        std::vector<double> dev;
        for (double t = 1.0; t < 2.8; t += 0.01)
            dev.push_back (cents (measureHz (y, (size_t) (t * fs) + (size_t) e.latencySamples(), (size_t) (0.02 * fs), fs, base), base));
        double m = 0; for (double d : dev) m += d; m /= dev.size();
        double v = 0; for (double d : dev) v += (d - m) * (d - m);
        sd[h] = std::sqrt (v / dev.size());
    }
    char b[160]; std::snprintf (b, sizeof b, "Humanize keeps more of a held note's natural movement (sd %.1fc -> %.1fc)", sd[0], sd[1]);
    check (sd[1] > sd[0] * 1.5, b);

    // A melody with leaps and scoops: no clicks at the joins.
    const int notes[] = { 57, 60, 64, 62, 67, 64, 60, 57 };
    auto mel = sing (fs, 2.4, [&] (double t) {
        const int k = std::min (7, (int) (t / 0.3));
        const double ph = std::fmod (t, 0.3);
        const double scoop = ph < 0.05 ? -60.0 * (1.0 - ph / 0.05) : 0.0;
        return 440.0 * std::pow (2.0, (notes[k] - 69 + (scoop + 25.0) / 100.0) / 12.0);
    });
    Engine e; e.prepare (fs, 1); e.setParams (tuneOnly (1.0f, 9, Minor)); e.reset();
    auto y = runEngine (e, mel);
    double din = 0, dout = 0, pin = 0, pout = 0;
    for (size_t i = 1; i < mel.size(); ++i) { din = std::max (din, (double) std::abs (mel[i] - mel[i - 1])); pin = std::max (pin, (double) std::abs (mel[i])); }
    for (size_t i = 1; i < y.size(); ++i)   { dout = std::max (dout, (double) std::abs (y[i] - y[i - 1]));  pout = std::max (pout, (double) std::abs (y[i])); }
    std::snprintf (b, sizeof b, "Melody with scoops at 100%%: no clicks (max step %.3f vs input %.3f, peak %.2f vs %.2f)", dout, din, pout, pin);
    check (dout < din * 1.6 && pout < pin * 1.5, b);
}

static void testCpu()
{
    std::printf ("CPU\n");
    const double fs = 48000.0;
    auto in = sing (fs, 4.0, [] (double t) { return 180.0 * (1.0 + 0.1 * std::sin (t)); });
    Params p; p.doubler = 0.5f; p.space = 0.5f; p.vibrato = 0.5f;
    Engine e; e.prepare (fs, 1); e.setParams (p); e.reset();
    const auto t0 = std::chrono::steady_clock::now();
    runEngine (e, in);
    const double secs = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
    char b[160]; std::snprintf (b, sizeof b, "Everything on, 48 kHz: %.1f%% of one core", 100.0 * secs / 4.0);
    check (secs / 4.0 < 0.25, b);
}

int main()
{
    testQuantize();
    testCorrection (44100.0);
    testCorrection (96000.0);
    testScale();
    testRanges();
    testVibrato();
    testFormants();
    testHumanizeAndJoins();
    testLatencyAndBypass();
    testStage();
    testLearn();
    testStability();
    testCpu();
    std::printf ("\n%d passed, %d failed\n", passes, failures);
    return failures == 0 ? 0 : 1;
}
