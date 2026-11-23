// Songbird — vocal polish by Humble Bexar Audio
// DSP core: pitch detection, pitch correction (PSOLA), key learning, vibrato,
// voice tone (smooth / warmth / presence / air), doubler and plate.
// Plain C++17, no JUCE dependency, so it can be unit-tested on its own.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace songbird
{
//==============================================================================
// Tuning constants
constexpr double kMinHz              = 75.0;    // lowest pitch tracked (low male)
constexpr double kMaxHz              = 1050.0;  // highest pitch tracked (high soprano)
constexpr double kDetectRateHz       = 16000.0; // detector runs on a decimated copy
constexpr double kDetectHopMs        = 4.0;     // a new pitch estimate this often
constexpr double kYinWindowMs        = 18.0;    // YIN integration window
constexpr float  kYinThreshold       = 0.15f;   // first-dip threshold
constexpr float  kVoicedMaxAperiod   = 0.30f;   // above this the frame is unvoiced
constexpr float  kGateDb             = -52.0f;  // quieter frames are unvoiced
constexpr double kMarkDelayMs        = 10.0;    // pitch marks lag the detector window
constexpr double kUnvoicedHopMs      = 5.0;     // grain spacing for breaths and consonants
constexpr float  kMaxShiftSemis      = 2.0f;    // never shift more than this
constexpr float  kHysteresisSemis    = 0.12f;   // stops the target flipping between notes
constexpr float  kHoldGapS           = 0.060f;  // short detection drop-outs keep the shift
constexpr float  kVibratoRateHz      = 5.4f;
constexpr float  kVibratoDepthSemis  = 0.38f;   // peak depth at Vibrato 100 %
constexpr float  kVibratoDelayS      = 0.22f;   // vibrato starts after the note has settled
constexpr float  kVibratoFadeS       = 0.45f;
constexpr float  kHumanizeHoldS      = 0.30f;   // a note counts as "held" after this long
constexpr float  kHumanizeMaxSlow    = 4.0f;    // Humanize 100 % = 5x slower on held notes
constexpr float  kLearnMaxSeconds    = 60.0f;   // Learn stops itself after this much singing
constexpr float  kLearnMinSeconds    = 3.0f;    // and needs at least this much
constexpr double kSectionFadeMs      = 20.0;

constexpr double kPi = 3.14159265358979323846;

enum Scale { Chromatic = 0, Major, Minor, MajorPentatonic, MinorPentatonic, NumScales };

inline const char* scaleName (int s)
{
    static const char* n[] = { "CHROMATIC", "MAJOR", "MINOR", "MAJ PENT", "MIN PENT" };
    return n[std::clamp (s, 0, NumScales - 1)];
}

inline const char* noteName (int pc)
{
    static const char* n[] = { "C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B" };
    return n[((pc % 12) + 12) % 12];
}

/** 12-bit mask of the pitch classes allowed by a key and scale (bit 0 = C). */
inline uint16_t scaleMask (int root, int scale)
{
    static const std::vector<int> degrees[NumScales] = {
        { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 },
        { 0, 2, 4, 5, 7, 9, 11 },
        { 0, 2, 3, 5, 7, 8, 10 },
        { 0, 2, 4, 7, 9 },
        { 0, 3, 5, 7, 10 },
    };
    uint16_t m = 0;
    for (int d : degrees[std::clamp (scale, 0, NumScales - 1)])
        m |= (uint16_t) (1u << (((root + d) % 12 + 12) % 12));
    return m;
}

inline bool noteAllowed (int note, uint16_t mask) { return ((mask >> (((note % 12) + 12) % 12)) & 1u) != 0; }

/** Nearest allowed note to a (fractional) MIDI pitch, with hysteresis around the current one. */
inline int quantizeNote (float midi, uint16_t mask, int current)
{
    if (mask == 0) mask = 0xFFF;

    if (current >= 0 && noteAllowed (current, mask))
    {
        int up = current + 1, down = current - 1;
        while (! noteAllowed (up, mask))   ++up;
        while (! noteAllowed (down, mask)) --down;
        const float upEdge   = 0.5f * (float) (current + up)   + kHysteresisSemis;
        const float downEdge = 0.5f * (float) (current + down) - kHysteresisSemis;
        if (midi < upEdge && midi > downEdge)
            return current;
    }

    const int base = (int) std::lround (midi);
    int best = base;
    float bestD = 1.0e9f;
    for (int n = base - 4; n <= base + 4; ++n)
        if (noteAllowed (n, mask) && std::abs (midi - (float) n) < bestD)
        {
            bestD = std::abs (midi - (float) n);
            best = n;
        }
    return best;
}

inline float hzToMidi (double hz) { return (float) (69.0 + 12.0 * std::log2 (hz / 440.0)); }

//==============================================================================
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    double z1 = 0, z2 = 0;

    inline float process (float x) noexcept
    {
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        if (std::abs (z1) < 1.0e-30) z1 = 0.0;
        if (std::abs (z2) < 1.0e-30) z2 = 0.0;
        return (float) y;
    }
    void reset() noexcept { z1 = z2 = 0.0; }

    void set (double nb0, double nb1, double nb2, double na0, double na1, double na2) noexcept
    {
        b0 = nb0 / na0; b1 = nb1 / na0; b2 = nb2 / na0; a1 = na1 / na0; a2 = na2 / na0;
    }
    void lowpass (double fs, double f, double q) noexcept
    {
        const double w = 2.0 * kPi * std::min (f, 0.49 * fs) / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highpass (double fs, double f, double q) noexcept
    {
        const double w = 2.0 * kPi * std::min (f, 0.49 * fs) / fs, c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void peak (double fs, double f, double q, double db) noexcept
    {
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * kPi * std::min (f, 0.49 * fs) / fs;
        const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void lowShelf (double fs, double f, double db) noexcept
    {
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * kPi * std::min (f, 0.49 * fs) / fs;
        const double c = std::cos (w), s = std::sin (w), al = s / 2.0 * std::sqrt (2.0), sa = 2.0 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * c + sa), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sa),
             (A + 1) + (A - 1) * c + sa, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sa);
    }
    void highShelf (double fs, double f, double db) noexcept
    {
        const double A = std::pow (10.0, db / 40.0), w = 2.0 * kPi * std::min (f, 0.49 * fs) / fs;
        const double c = std::cos (w), s = std::sin (w), al = s / 2.0 * std::sqrt (2.0), sa = 2.0 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + sa), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sa),
             (A + 1) - (A - 1) * c + sa, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sa);
    }
};

//==============================================================================
/** Lock-free single-producer / single-consumer ring (audio thread -> editor). */
template <typename T, uint32_t N>
struct SpscRing
{
    std::array<T, N> buf {};
    std::atomic<uint32_t> w { 0 }, r { 0 };

    bool push (const T& v) noexcept
    {
        const uint32_t wi = w.load (std::memory_order_relaxed);
        if (wi - r.load (std::memory_order_acquire) >= N) return false;
        buf[wi % N] = v;
        w.store (wi + 1, std::memory_order_release);
        return true;
    }
    bool pop (T& v) noexcept
    {
        const uint32_t ri = r.load (std::memory_order_relaxed);
        if (ri == w.load (std::memory_order_acquire)) return false;
        v = buf[ri % N];
        r.store (ri + 1, std::memory_order_release);
        return true;
    }
};

inline float hermite (const float* buf, uint32_t mask, double pos) noexcept
{
    const double fl = std::floor (pos);
    const int64_t i = (int64_t) fl;
    const float f = (float) (pos - fl);
    const float xm1 = buf[(uint64_t) (i - 1) & mask], x0 = buf[(uint64_t) i & mask];
    const float x1 = buf[(uint64_t) (i + 1) & mask], x2 = buf[(uint64_t) (i + 2) & mask];
    const float c1 = 0.5f * (x1 - xm1);
    const float c2 = xm1 - 2.5f * x0 + 2.0f * x1 - 0.5f * x2;
    const float c3 = 0.5f * (x2 - xm1) + 1.5f * (x0 - x1);
    return ((c3 * f + c2) * f + c1) * f + x0;
}

inline uint32_t nextPow2 (uint32_t v) { uint32_t p = 1; while (p < v) p <<= 1; return p; }

//==============================================================================
/** YIN pitch detector running on a decimated copy of the signal. */
class PitchDetector
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        D = std::max (1, (int) std::lround (fs / kDetectRateHz));
        ds = fs / D;
        maxLag = (int) std::ceil (ds / kMinHz) + 1;
        minLag = std::max (2, (int) std::floor (ds / kMaxHz));
        W = std::max ((int) std::lround (kYinWindowMs * 1.0e-3 * ds), maxLag);
        len = W + maxLag + 2;
        size = nextPow2 ((uint32_t) len * 2);
        ring.assign (size, 0.0f);
        scratch.assign ((size_t) len, 0.0f);
        df.assign ((size_t) maxLag + 2, 0.0);
        cm.assign ((size_t) maxLag + 2, 1.0);
        hop = std::max (1, (int) std::lround (kDetectHopMs * 1.0e-3 * ds));
        aa1.lowpass (fs, 0.42 * ds, 0.5412);
        aa2.lowpass (fs, 0.42 * ds, 1.3066);
        reset();
    }

    void reset()
    {
        std::fill (ring.begin(), ring.end(), 0.0f);
        aa1.reset(); aa2.reset();
        w = 0; phase = 0; hopCount = 0;
        isVoiced = false; periodFull = fs / 200.0; aperiod = 1.0f; levelDb = -120.0f;
        histN = 0;
    }

    /** Feed one full-rate sample. Returns true when a new estimate is ready. */
    bool push (float x) noexcept
    {
        if (D > 1)
        {
            x = aa2.process (aa1.process (x));
            if (++phase < D) return false;
            phase = 0;
        }
        ring[w & (size - 1)] = x;
        ++w;
        if (++hopCount < hop || w < (uint64_t) len) return false;
        hopCount = 0;
        analyse();
        return true;
    }

    bool   voiced() const noexcept       { return isVoiced; }
    double period() const noexcept       { return periodFull; }   // full-rate samples
    float  aperiodicity() const noexcept { return aperiod; }
    float  level() const noexcept        { return levelDb; }
    double hopSeconds() const noexcept   { return (double) hop / ds; }

private:
    void analyse() noexcept
    {
        const uint32_t m = size - 1;
        double e = 0.0;
        for (int i = 0; i < len; ++i)
        {
            const float s = ring[(w - (uint64_t) len + (uint64_t) i) & m];
            scratch[(size_t) i] = s;
            e += (double) s * s;
        }
        levelDb = (float) (10.0 * std::log10 (e / len + 1.0e-20));

        const float* s = scratch.data();
        for (int tau = 1; tau <= maxLag; ++tau)
        {
            double d = 0.0;
            for (int j = 0; j < W; ++j)
            {
                const double diff = (double) s[j] - (double) s[j + tau];
                d += diff * diff;
            }
            df[(size_t) tau] = d;
        }
        double running = 0.0;
        cm[0] = 1.0;
        for (int tau = 1; tau <= maxLag; ++tau)
        {
            running += df[(size_t) tau];
            cm[(size_t) tau] = running > 1.0e-20 ? df[(size_t) tau] * tau / running : 1.0;
        }

        int t = -1;
        for (int tau = minLag; tau < maxLag; ++tau)
            if (cm[(size_t) tau] < kYinThreshold)
            {
                while (tau + 1 < maxLag && cm[(size_t) tau + 1] < cm[(size_t) tau]) ++tau;
                t = tau;
                break;
            }
        if (t < 0)
        {
            t = minLag;
            for (int tau = minLag; tau < maxLag; ++tau)
                if (cm[(size_t) tau] < cm[(size_t) t]) t = tau;
        }

        const double a = cm[(size_t) t - 1], b = cm[(size_t) t], c = cm[(size_t) t + 1];
        const double den = a - 2.0 * b + c;
        double off = den > 1.0e-12 ? 0.5 * (a - c) / den : 0.0;
        off = std::clamp (off, -0.5, 0.5);
        aperiod = (float) b;

        const bool v = levelDb > kGateDb && aperiod < kVoicedMaxAperiod && t > minLag && t < maxLag - 1;
        if (! v)
        {
            isVoiced = false;
            histN = 0;
            return;
        }

        // Median of the last three estimates removes single-frame octave slips.
        const double p = (t + off) * D;
        hist[2] = hist[1]; hist[1] = hist[0]; hist[0] = p;
        histN = std::min (histN + 1, 3);
        if (histN == 3)
        {
            double x0 = hist[0], x1 = hist[1], x2 = hist[2];
            periodFull = std::max (std::min (x0, x1), std::min (std::max (x0, x1), x2));
        }
        else
            periodFull = p;
        isVoiced = true;
    }

    double fs = 48000.0, ds = 16000.0;
    int D = 3, maxLag = 0, minLag = 2, W = 0, len = 0, hop = 64, phase = 0, hopCount = 0;
    uint32_t size = 0;
    uint64_t w = 0;
    std::vector<float> ring, scratch;
    std::vector<double> df, cm;
    Biquad aa1, aa2;
    bool isVoiced = false;
    double periodFull = 240.0;
    float aperiod = 1.0f, levelDb = -120.0f;
    double hist[3] {};
    int histN = 0;
};

//==============================================================================
/** Pitch-synchronous overlap-add pitch shifter (keeps the voice's formants in place). */
class Psola
{
public:
    void prepare (double sampleRate, int numChannels)
    {
        fs = sampleRate;
        chans = std::clamp (numChannels, 1, 2);
        pMax = fs / kMinHz;
        markDelay = std::ceil (kMarkDelayMs * 1.0e-3 * fs);
        guard = std::max (1.5 * pMax + 2.0, markDelay + 0.6 * pMax + 2.0);
        latency = (int) std::ceil (guard + pMax + 4.0);
        unvoicedHop = kUnvoicedHopMs * 1.0e-3 * fs;
        size = nextPow2 ((uint32_t) (latency * 2 + (int) pMax * 4 + 64));
        for (int c = 0; c < 2; ++c)
        {
            in[c].assign (size, 0.0f);
            acc[c].assign (size, 0.0f);
        }
        wsum.assign (size, 0.0f);
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c)
        {
            std::fill (in[c].begin(), in[c].end(), 0.0f);
            std::fill (acc[c].begin(), acc[c].end(), 0.0f);
        }
        std::fill (wsum.begin(), wsum.end(), 0.0f);
        written = 0;
        nextMark = 0.0;
        nextSynth = 0.0;
        markHead = markTail = 0;
        curPeriod = unvoicedHop;
        curRatio = 1.0;
    }

    int latencySamples() const noexcept { return latency; }

    /** Called whenever the detector has a new estimate. */
    void setAnalysis (double period, double ratio) noexcept
    {
        curPeriod = std::clamp (period, fs / kMaxHz * 0.9, pMax);
        curRatio = std::clamp (ratio, 0.5, 2.0);
    }

    /** Processes one frame in place: io[c] in, shifted out. dry[c] receives the input delayed by the latency. */
    void processFrame (float* io, float* dry) noexcept
    {
        const uint32_t m = size - 1;
        for (int c = 0; c < chans; ++c)
            in[c][written & m] = io[c];
        ++written;

        const double newest = (double) (written - 1);

        while (nextMark <= newest - markDelay)
        {
            marks[markHead & kMarkMask] = { nextMark, curPeriod, curRatio };
            ++markHead;
            if (markHead - markTail > kMarkMask) ++markTail;
            nextMark += curPeriod;
        }

        while (nextSynth <= newest - guard)
            synthGrain();

        const int64_t t = (int64_t) written - 1 - latency;
        for (int c = 0; c < chans; ++c)
        {
            if (t < 0) { io[c] = 0.0f; dry[c] = 0.0f; continue; }
            const uint32_t i = (uint32_t) t & m;
            const float ws = wsum[i];
            io[c] = ws > 1.0e-3f ? acc[c][i] / ws : 0.0f;
            dry[c] = in[c][i];
            acc[c][i] = 0.0f;
        }
        if (t >= 0) wsum[(uint32_t) t & m] = 0.0f;
    }

private:
    struct Mark { double pos, period, ratio; };
    static constexpr uint64_t kMarkMask = 4095;

    void synthGrain() noexcept
    {
        const double s = nextSynth;
        if (markHead == markTail)
        {
            nextSynth += unvoicedHop;
            return;
        }
        while (markTail + 1 < markHead && marks[(markTail + 1) & kMarkMask].pos <= s)
            ++markTail;

        Mark mk = marks[markTail & kMarkMask];
        if (markTail + 1 < markHead)
        {
            const Mark& nb = marks[(markTail + 1) & kMarkMask];
            if (std::abs (nb.pos - s) < std::abs (mk.pos - s)) mk = nb;
        }

        const double P = mk.period;
        const uint32_t m = size - 1;
        const int64_t k0 = (int64_t) std::ceil (s - P), k1 = (int64_t) std::floor (s + P);
        const double invP = kPi / P;
        for (int64_t k = k0; k <= k1; ++k)
        {
            const double off = (double) k - s;
            const float wgt = (float) (0.5 + 0.5 * std::cos (off * invP));
            const double src = mk.pos + off;
            const uint32_t oi = (uint32_t) k & m;
            for (int c = 0; c < chans; ++c)
                acc[c][oi] += wgt * hermite (in[c].data(), m, src);
            wsum[oi] += wgt;
        }
        nextSynth = s + P / mk.ratio;
    }

    double fs = 48000.0, pMax = 640.0, markDelay = 480.0, guard = 1000.0, unvoicedHop = 240.0;
    int latency = 1700, chans = 1;
    uint32_t size = 0;
    std::vector<float> in[2], acc[2], wsum;
    uint64_t written = 0;
    double nextMark = 0.0, nextSynth = 0.0, curPeriod = 240.0, curRatio = 1.0;
    std::array<Mark, kMarkMask + 1> marks {};
    uint64_t markHead = 0, markTail = 0;
};

//==============================================================================
/** Listens to a performance and works out its key (Krumhansl-Kessler profiles). */
class KeyLearner
{
public:
    struct Result { bool ok = false; int key = 0; int scale = Major; float confidence = 0.0f; };

    void start() noexcept { hist.fill (0.0); seconds = 0.0f; active = true; autoStopped = false; }
    void stop() noexcept  { active = false; }
    bool isActive() const noexcept { return active; }
    bool stoppedByItself() const noexcept { return autoStopped; }
    float voicedSeconds() const noexcept { return seconds; }

    void add (float midi, float dt) noexcept
    {
        if (! active) return;
        seconds += dt;
        const float r = midi - std::round (midi);
        if (std::abs (r) < 0.4f)
            hist[(size_t) ((((int) std::lround (midi)) % 12 + 12) % 12)] += dt * (1.0 - 2.0 * std::abs (r));
        if (seconds >= kLearnMaxSeconds) { active = false; autoStopped = true; }
    }

    Result finish() const noexcept
    {
        static const double major[12] = { 6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88 };
        static const double minor[12] = { 6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17 };
        Result res;
        if (seconds < kLearnMinSeconds) return res;

        double best = -2.0, second = -2.0;
        for (int sc = 0; sc < 2; ++sc)
            for (int root = 0; root < 12; ++root)
            {
                const double* prof = sc == 0 ? major : minor;
                double mx = 0, my = 0;
                for (int i = 0; i < 12; ++i) { mx += hist[(size_t) i]; my += prof[(i - root + 12) % 12]; }
                mx /= 12; my /= 12;
                double sxy = 0, sxx = 0, syy = 0;
                for (int i = 0; i < 12; ++i)
                {
                    const double dx = hist[(size_t) i] - mx, dy = prof[(i - root + 12) % 12] - my;
                    sxy += dx * dy; sxx += dx * dx; syy += dy * dy;
                }
                const double r = sxx > 0 && syy > 0 ? sxy / std::sqrt (sxx * syy) : -1.0;
                if (r > best) { second = best; best = r; res.key = root; res.scale = sc == 0 ? Major : Minor; }
                else if (r > second) second = r;
            }
        res.ok = best > 0.3;
        res.confidence = (float) std::clamp ((best - second) * 5.0 + best * 0.5, 0.0, 1.0);
        return res;
    }

private:
    std::array<double, 12> hist {};
    float seconds = 0.0f;
    bool active = false, autoStopped = false;
};

//==============================================================================
/** Small 8-line feedback-delay-network plate. */
class Plate
{
public:
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        const double sc = fs / 44100.0;
        static const int base[8] = { 1087, 1283, 1489, 1697, 1877, 2083, 2293, 2477 };
        static const int ap[4] = { 142, 107, 379, 277 };
        for (int i = 0; i < 8; ++i)
        {
            len[i] = std::max (8, (int) std::lround (base[i] * sc));
            line[i].assign ((size_t) len[i], 0.0f);
        }
        for (int i = 0; i < 4; ++i)
        {
            apLen[i] = std::max (4, (int) std::lround (ap[i] * sc));
            apBuf[i].assign ((size_t) apLen[i], 0.0f);
        }
        preLen = std::max (1, (int) std::lround (0.022 * fs));
        pre.assign ((size_t) preLen, 0.0f);
        hp.highpass (fs, 180.0, 0.707);
        dampA = (float) std::exp (-2.0 * kPi * 6500.0 / fs);
        setDecay (2.0);
        reset();
    }

    void setDecay (double rt60)
    {
        for (int i = 0; i < 8; ++i)
            g[i] = (float) std::pow (10.0, -3.0 * len[i] / (fs * rt60));
    }

    void reset()
    {
        for (auto& l : line) std::fill (l.begin(), l.end(), 0.0f);
        for (auto& a : apBuf) std::fill (a.begin(), a.end(), 0.0f);
        std::fill (pre.begin(), pre.end(), 0.0f);
        std::fill (std::begin (damp), std::end (damp), 0.0f);
        std::fill (std::begin (pos), std::end (pos), 0);
        std::fill (std::begin (apPos), std::end (apPos), 0);
        prePos = 0;
        hp.reset();
    }

    inline void process (float x, float& outL, float& outR) noexcept
    {
        x = hp.process (x);
        float d = pre[(size_t) prePos];
        pre[(size_t) prePos] = x;
        if (++prePos >= preLen) prePos = 0;

        for (int i = 0; i < 4; ++i)
        {
            const float b = apBuf[i][(size_t) apPos[i]];
            const float v = d + 0.6f * b;
            apBuf[i][(size_t) apPos[i]] = std::abs (v) < 1.0e-25f ? 0.0f : v;
            d = b - 0.6f * v;
            if (++apPos[i] >= apLen[i]) apPos[i] = 0;
        }

        float y[8], v[8], sum = 0.0f;
        for (int i = 0; i < 8; ++i)
        {
            y[i] = line[i][(size_t) pos[i]];
            damp[i] = y[i] + dampA * (damp[i] - y[i]);
            if (std::abs (damp[i]) < 1.0e-25f) damp[i] = 0.0f;
            v[i] = damp[i] * g[i];
            sum += v[i];
        }
        const float hh = 0.25f * sum;
        for (int i = 0; i < 8; ++i)
        {
            line[i][(size_t) pos[i]] = d + v[i] - hh;
            if (++pos[i] >= len[i]) pos[i] = 0;
        }
        outL = 0.35f * (y[0] - y[2] + y[4] - y[6] + 0.5f * (y[1] + y[5]));
        outR = 0.35f * (y[1] - y[3] + y[5] - y[7] + 0.5f * (y[2] + y[6]));
    }

private:
    double fs = 48000.0;
    std::vector<float> line[8], apBuf[4], pre;
    int len[8] {}, pos[8] {}, apLen[4] {}, apPos[4] {}, preLen = 1, prePos = 0;
    float g[8] {}, damp[8] {}, dampA = 0.4f;
    Biquad hp;
};

//==============================================================================
struct Params
{
    int   key        = 0;          // 0 = C ... 11 = B
    int   scale      = Chromatic;
    float correction = 0.60f;      // 0..1
    float humanize   = 0.40f;      // 0..1
    float vibrato    = 0.0f;       // 0..1
    float smooth     = 0.35f;      // 0..1
    float warmth     = 0.30f;      // 0..1
    float presence   = 0.35f;      // 0..1
    float air        = 0.30f;      // 0..1
    float doubler    = 0.0f;       // 0..1
    float space      = 0.20f;      // 0..1
    float outputDb   = 0.0f;       // -24..+24
    bool  tuneOn = true, voiceOn = true, stageOn = true;
};

struct DisplayFrame
{
    float inMidi = 0.0f, outMidi = 0.0f;  // fractional MIDI pitch, before and after
    int   target = -1;                    // note it's tuning to, -1 when unvoiced
    bool  voiced = false;
};

//==============================================================================
class Engine
{
public:
    void prepare (double sampleRate, int numInputChannels)
    {
        fs = sampleRate;
        inChans = std::clamp (numInputChannels, 1, 2);
        det.prepare (fs);
        psola.prepare (fs, inChans);
        plate.prepare (fs);
        dblSize = nextPow2 ((uint32_t) (0.06 * fs) + 8);
        dbl.assign (dblSize, 0.0f);
        sectionA = (float) (1.0 - std::exp (-1.0 / (kSectionFadeMs * 1.0e-3 * fs)));
        attA = (float) (1.0 - std::exp (-1.0 / (0.003 * fs)));
        relA = (float) (1.0 - std::exp (-1.0 / (0.150 * fs)));
        for (auto& v : voice) v.hpf.highpass (fs, 75.0, 0.707);
        unvoicedPeriod = kUnvoicedHopMs * 1.0e-3 * fs;
        reset();
    }

    void reset()
    {
        det.reset(); psola.reset(); plate.reset();
        std::fill (dbl.begin(), dbl.end(), 0.0f);
        dblPos = 0;
        for (auto& v : voice) { v.hpf.reset(); v.warm.reset(); v.mud.reset(); v.pres.reset(); v.air.reset(); }
        env = 0.0f;
        shift = 0.0f; curNote = -1; noteAge = 0.0f; gapTime = 1.0f; vibPhase = 0.0;
        lfo[0] = 0.0; lfo[1] = 0.7;
        tuneG   = p.tuneOn  ? 1.0f : 0.0f;
        voiceG  = p.voiceOn ? 1.0f : 0.0f;
        stageG  = p.stageOn ? 1.0f : 0.0f;
        outG    = (float) std::pow (10.0, p.outputDb / 20.0);
        cur = p;
        updateVoiceFilters (true);
    }

    void setParams (const Params& np) noexcept { p = np; mask = scaleMask (p.key, p.scale); }
    const Params& params() const noexcept { return p; }

    int latencySamples() const noexcept { return psola.latencySamples(); }

    // ---- Learn (call from any thread; applied on the audio thread)
    void requestLearn (bool start) noexcept { learnRequest.store (start ? 1 : 2); }
    bool isLearning() const noexcept { return learning.load(); }
    float learnSeconds() const noexcept { return learnSecs.load(); }
    /** Returns true once after Learn has finished; fills r. */
    bool takeLearnResult (KeyLearner::Result& r) noexcept
    {
        if (! resultReady.load (std::memory_order_acquire)) return false;
        r = learnResult;
        resultReady.store (false, std::memory_order_release);
        return true;
    }

    SpscRing<DisplayFrame, 4096> display;
    std::atomic<float> grMeter { 0.0f };

    /** in: numIn channels (1 or 2). out: 2 channels (or 1). May alias. */
    void process (const float* const* in, int numIn, float* const* out, int numOut, int n) noexcept
    {
        handleLearnRequests();

        int done = 0;
        while (done < n)
        {
            const int chunk = std::min (32, n - done);
            smoothParams (chunk);
            for (int i = 0; i < chunk; ++i)
            {
                const int s = done + i;
                float x[2];
                x[0] = in[0][s];
                x[1] = (numIn > 1 && inChans > 1) ? in[1][s] : x[0];
                processFrame (x);
                out[0][s] = x[0];
                if (numOut > 1) out[1][s] = x[1];
            }
            done += chunk;
        }
        grMeter.store (grNow);
        learnSecs.store (learner.voicedSeconds());
        if (learning.load() && ! learner.isActive())
            finishLearn();
    }

private:
    struct VoiceCh { Biquad hpf, warm, mud, pres, air; };

    void handleLearnRequests() noexcept
    {
        const int req = learnRequest.exchange (0);
        if (req == 1) { learner.start(); learning.store (true); }
        else if (req == 2 && learning.load()) { learner.stop(); finishLearn(); }
    }

    void finishLearn() noexcept
    {
        learnResult = learner.finish();
        learning.store (false);
        resultReady.store (true, std::memory_order_release);
    }

    void smoothParams (int chunk) noexcept
    {
        const float a = 1.0f - std::pow (1.0f - sectionA, (float) chunk);
        auto glide = [a] (float& v, float target) { v += (target - v) * a; if (std::abs (v - target) < 1.0e-4f) v = target; };
        glide (tuneG,  p.tuneOn  ? 1.0f : 0.0f);
        glide (voiceG, p.voiceOn ? 1.0f : 0.0f);
        glide (stageG, p.stageOn ? 1.0f : 0.0f);
        glide (outG, (float) std::pow (10.0, std::clamp (p.outputDb, -24.0f, 24.0f) / 20.0));
        glide (cur.smooth, p.smooth);
        glide (cur.warmth, p.warmth);
        glide (cur.presence, p.presence);
        glide (cur.air, p.air);
        glide (cur.doubler, p.doubler);
        glide (cur.space, p.space);
        updateVoiceFilters (false);
    }

    void updateVoiceFilters (bool force) noexcept
    {
        if (! force && cur.warmth == fW && cur.presence == fP && cur.air == fA) return;
        fW = cur.warmth; fP = cur.presence; fA = cur.air;
        for (auto& v : voice)
        {
            v.warm.lowShelf (fs, 190.0, 4.0 * fW);
            v.mud.peak (fs, 420.0, 1.0, -2.5 * fW);
            v.pres.peak (fs, 3200.0, 0.9, 6.0 * fP);
            v.air.highShelf (fs, 11000.0, 7.0 * fA);
        }
    }

    void updateTuner (double dt) noexcept
    {
        const float fdt = (float) dt;
        DisplayFrame fr;
        if (det.voiced())
        {
            const float midi = hzToMidi (fs / det.period());
            gapTime = 0.0f;
            const int tgt = quantizeNote (midi, mask, curNote);
            if (tgt != curNote) { curNote = tgt; noteAge = 0.0f; vibPhase = 0.0; }
            else noteAge += fdt;

            const float c = std::clamp (p.correction, 0.0f, 1.0f);
            const float desired = c > 0.0f ? ((float) tgt - midi) * std::min (1.0f, c * 3.0f) : 0.0f;
            float tau = 0.001f + 0.4f * (1.0f - c) * (1.0f - c);
            tau *= 1.0f + std::clamp (p.humanize, 0.0f, 1.0f) * kHumanizeMaxSlow * std::min (1.0f, noteAge / kHumanizeHoldS);
            shift += (desired - shift) * (1.0f - std::exp (-fdt / tau));

            float vib = 0.0f;
            if (p.vibrato > 0.0f && noteAge > kVibratoDelayS)
            {
                const float envv = std::min (1.0f, (noteAge - kVibratoDelayS) / kVibratoFadeS);
                vibPhase += 2.0 * kPi * kVibratoRateHz * dt;
                if (vibPhase > 2.0 * kPi) vibPhase -= 2.0 * kPi;
                vib = p.vibrato * kVibratoDepthSemis * envv * (float) std::sin (vibPhase);
            }
            const float total = std::clamp (shift + vib, -kMaxShiftSemis, kMaxShiftSemis);
            psola.setAnalysis (det.period(), std::pow (2.0, total / 12.0));
            learner.add (midi, fdt);

            fr.inMidi = midi; fr.outMidi = midi + (p.tuneOn ? total : 0.0f); fr.target = tgt; fr.voiced = true;
        }
        else
        {
            gapTime += fdt;
            if (gapTime > kHoldGapS)
            {
                shift *= std::exp (-fdt / 0.03f);
                curNote = -1; noteAge = 0.0f; vibPhase = 0.0;
            }
            psola.setAnalysis (unvoicedPeriod, 1.0);
        }
        if (++displayCount >= 2) { displayCount = 0; display.push (fr); }
    }

    inline void processFrame (float* x) noexcept
    {
        // ---- detection on the mono sum
        const float mono = inChans > 1 ? 0.5f * (x[0] + x[1]) : x[0];
        if (det.push (mono))
            updateTuner (det.hopSeconds());

        // ---- tune
        float dry[2] = { 0.0f, 0.0f };
        float tuned[2] = { x[0], x[1] };
        psola.processFrame (tuned, dry);
        if (inChans == 1) { tuned[1] = tuned[0]; dry[1] = dry[0]; }
        float y[2];
        for (int c = 0; c < 2; ++c)
            y[c] = tuneG >= 1.0f ? tuned[c] : (tuneG <= 0.0f ? dry[c] : dry[c] + tuneG * (tuned[c] - dry[c]));

        // ---- voice: smooth (compressor), tone, warmth saturation
        if (voiceG > 0.0f)
        {
            const int nc = inChans;
            float v[2] = { voice[0].hpf.process (y[0]), 0.0f };
            v[1] = nc > 1 ? voice[1].hpf.process (y[1]) : v[0];

            float gain = 1.0f;
            const float sm = cur.smooth;
            const float lvl = std::max (std::abs (v[0]), std::abs (v[1]));
            env += (lvl - env) * (lvl > env ? attA : relA);
            if (env < 1.0e-12f) env = 0.0f;
            grNow = 0.0f;
            if (sm > 0.0f)
            {
                const float thr = -8.0f - 22.0f * sm, ratio = 1.5f + 2.5f * sm, knee = 8.0f;
                const float over = 20.0f * std::log10 (env + 1.0e-9f) - thr;
                float gr = 0.0f;
                if (over > knee * 0.5f)       gr = (1.0f / ratio - 1.0f) * over;
                else if (over > -knee * 0.5f) gr = (1.0f / ratio - 1.0f) * (over + knee * 0.5f) * (over + knee * 0.5f) / (2.0f * knee);
                const float makeup = 0.35f * (-thr) * (1.0f - 1.0f / ratio);
                grNow = -gr;
                gain = std::pow (10.0f, (gr + makeup) / 20.0f);
            }
            const float a = 0.6f * cur.warmth;
            for (int c = 0; c < nc; ++c)
            {
                auto& vc = voice[c];
                float s = v[c] * gain;
                s = vc.air.process (vc.pres.process (vc.mud.process (vc.warm.process (s))));
                if (a > 0.0f) s += a * (std::tanh (1.5f * s) / 1.5f - s);
                v[c] = s;
            }
            if (nc == 1) v[1] = v[0];
            for (int c = 0; c < 2; ++c)
                y[c] = voiceG >= 1.0f ? v[c] : y[c] + voiceG * (v[c] - y[c]);
        }
        else
            grNow = 0.0f;

        // ---- stage: doubler and plate
        if (stageG > 0.0f && (cur.doubler > 0.0f || cur.space > 0.0f))
        {
            const float m = 0.5f * (y[0] + y[1]);
            const uint32_t dm = dblSize - 1;
            dbl[dblPos & dm] = m;
            float l = y[0], r = y[1];

            if (cur.doubler > 0.0f)
            {
                static const double base[2] = { 0.017, 0.026 }, depth[2] = { 0.0011, 0.0014 }, rate[2] = { 0.31, 0.23 };
                float tap[2];
                for (int k = 0; k < 2; ++k)
                {
                    lfo[k] += 2.0 * kPi * rate[k] / fs;
                    if (lfo[k] > 2.0 * kPi) lfo[k] -= 2.0 * kPi;
                    const double d = (base[k] + depth[k] * std::sin (lfo[k])) * fs;
                    tap[k] = hermite (dbl.data(), dm, (double) dblPos - d);
                }
                const float g = 0.7f * cur.doubler * stageG, duck = 1.0f - 0.25f * cur.doubler * stageG;
                l = l * duck + g * (tap[0] + 0.25f * tap[1]);
                r = r * duck + g * (tap[1] + 0.25f * tap[0]);
            }
            ++dblPos;

            float wl = 0.0f, wr = 0.0f;
            plate.process (m, wl, wr);
            const float wet = 0.6f * cur.space * stageG;
            y[0] = l + wet * wl;
            y[1] = r + wet * wr;
        }

        x[0] = y[0] * outG;
        x[1] = y[1] * outG;
    }

    double fs = 48000.0;
    int inChans = 1;
    Params p, cur;
    uint16_t mask = 0xFFF;
    PitchDetector det;
    Psola psola;
    KeyLearner learner;
    Plate plate;
    VoiceCh voice[2];
    std::vector<float> dbl;
    uint32_t dblSize = 4096;
    uint64_t dblPos = 0;
    double lfo[2] {}, vibPhase = 0.0, unvoicedPeriod = 240.0;
    float env = 0.0f, grNow = 0.0f, attA = 0.01f, relA = 0.001f, sectionA = 0.001f;
    float fW = -1.0f, fP = -1.0f, fA = -1.0f;
    float tuneG = 1.0f, voiceG = 1.0f, stageG = 1.0f, outG = 1.0f;
    float shift = 0.0f, noteAge = 0.0f, gapTime = 1.0f;
    int curNote = -1, displayCount = 0;

    std::atomic<int> learnRequest { 0 };
    std::atomic<bool> learning { false }, resultReady { false };
    std::atomic<float> learnSecs { 0.0f };
    KeyLearner::Result learnResult;
};

} // namespace songbird
