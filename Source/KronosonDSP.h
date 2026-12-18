#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

namespace kronoson
{
static constexpr double kPi = 3.14159265358979323846;
static constexpr double kTwoPi = 2.0 * kPi;

struct Params
{
    int inputType = 1;              // 0 Soprano, 1 Alto/Tenor, 2 Low Male, 3 Instrument
    int key = 0;                    // 0..11 (C..B)
    int scale = 0;                  // 0..6
    float inputGainDb = 0.0f;       // -24..+12 dB
    float detuneCents = 0.0f;       // -100..+100
    float tracking = 0.5f;          // 0..1
    float retuneMs = 18.0f;         // 0..200 ms
    float flexTune = 0.25f;         // 0..1 nonlinear error weighting
    float humanize = 0.35f;         // 0..1 relaxes attack scoop & sustained notes
    float vibratoPreserve = 0.75f;  // 0..1 keep natural vibrato
    float sibilantBalanceDb = 0.0f; // -12..+6 dB
    float formantUp = 1.0f;         // 0..1 directional tilt comp (upward)
    float formantDown = 0.5f;       // 0..1 directional tilt comp (downward)
    float mix = 1.0f;               // 0..1 dry/wet
    float outputGainDb = 0.0f;      // -24..+12 dB
    bool studioMode = true;         // false = Live (~12 ms), true = Studio (~25 ms)
    bool bypass = false;
};

struct Telemetry
{
    float detectedMidi = -1.0f;     // -1 when unvoiced/silent
    float targetMidi = -1.0f;       // quantized note target
    float outputMidi = -1.0f;       // resulting tuned pitch
    float centsError = 0.0f;        // raw - target in cents
    float shiftCents = 0.0f;        // applied correction in cents
    float sibilant = 0.0f;          // 0..1
    float humanizeActivity = 0.0f;  // 0..1 live LED activity
    float flexActivity = 0.0f;      // 0..1 live LED activity
    float inputPeak = 0.0f;         // linear peak (post input gain)
    float outputPeak = 0.0f;        // linear peak (post output gain)
    float inputRms = 0.0f;
    int latencySamples = 0;
};

class ScaleQuantizer
{
public:
    ScaleQuantizer()
    {
        for (auto& s : userNoteEnabled)
            s = true;
    }

    double quantize(double midiIn, int key, int scaleIdx) const noexcept
    {
        const int sIdx = std::clamp(scaleIdx, 0, static_cast<int>(kScales.size()) - 1);
        const auto& mask = kScales[static_cast<size_t>(sIdx)];
        const int base = static_cast<int>(std::floor(midiIn));

        double bestNote = std::round(midiIn);
        double bestDist = 1.0e9;

        for (int n = base - 12; n <= base + 12; ++n)
        {
            const int degree = ((n - key) % 12 + 12) % 12;
            const int absClass = ((n % 12) + 12) % 12;
            if (!mask[static_cast<size_t>(degree)] || !userNoteEnabled[static_cast<size_t>(absClass)])
                continue;

            const double dist = std::abs(midiIn - static_cast<double>(n));
            if (dist < bestDist)
            {
                bestDist = dist;
                bestNote = static_cast<double>(n);
            }
        }
        return bestNote;
    }

private:
    static constexpr std::array<std::array<bool, 12>, 7> kScales {{
        { true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true  }, // Chromatic
        { true,  false, true,  false, true,  true,  false, true,  false, true,  false, true  }, // Major
        { true,  false, true,  true,  false, true,  false, true,  true,  false, true,  false }, // Minor
        { true,  false, true,  true,  false, true,  false, true,  true,  false, false, true  }, // Harmonic Minor
        { true,  false, true,  true,  false, true,  false, true,  false, true,  true,  false }, // Dorian
        { true,  false, false, true,  false, true,  false, true,  false, false, true,  false }, // Min Pentatonic
        { true,  false, true,  false, true,  false, false, true,  false, true,  false, false }  // Maj Pentatonic
    }};

    std::array<bool, 12> userNoteEnabled {};
};

class SimpleBiquad
{
public:
    void reset() noexcept { z1 = 0.0f; z2 = 0.0f; }

    void setHighShelf(double sr, double freqHz, double gainDb) noexcept
    {
        if (std::abs(gainDb) < 0.01)
        {
            c_b0 = 1.0f; c_b1 = 0.0f; c_b2 = 0.0f;
            c_a1 = 0.0f; c_a2 = 0.0f;
            return;
        }

        const double A = std::pow(10.0, gainDb / 40.0);
        const double w0 = kTwoPi * std::clamp(freqHz, 80.0, sr * 0.45) / sr;
        const double cosw = std::cos(w0);
        const double sinw = std::sin(w0);
        const double alpha = (sinw * 0.5) * std::sqrt(2.0);
        const double twoSqrtAAlpha = 2.0 * std::sqrt(A) * alpha;

        const double b0 = A * ((A + 1.0) + (A - 1.0) * cosw + twoSqrtAAlpha);
        const double b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosw);
        const double b2 = A * ((A + 1.0) + (A - 1.0) * cosw - twoSqrtAAlpha);
        const double a0 = (A + 1.0) - (A - 1.0) * cosw + twoSqrtAAlpha;
        const double a1 = 2.0 * ((A - 1.0) - (A + 1.0) * cosw);
        const double a2 = (A + 1.0) - (A - 1.0) * cosw - twoSqrtAAlpha;

        const double invA0 = 1.0 / a0;
        c_b0 = static_cast<float>(b0 * invA0);
        c_b1 = static_cast<float>(b1 * invA0);
        c_b2 = static_cast<float>(b2 * invA0);
        c_a1 = static_cast<float>(a1 * invA0);
        c_a2 = static_cast<float>(a2 * invA0);
    }

    inline float process(float x) noexcept
    {
        const float y = c_b0 * x + z1;
        z1 = c_b1 * x - c_a1 * y + z2;
        z2 = c_b2 * x - c_a2 * y;
        return y;
    }

private:
    float c_b0 = 1.0f, c_b1 = 0.0f, c_b2 = 0.0f, c_a1 = 0.0f, c_a2 = 0.0f;
    float z1 = 0.0f, z2 = 0.0f;
};

class KronosonEngine
{
public:
    void prepare(double newSampleRate)
    {
        sampleRate = std::max(8000.0, newSampleRate);

        inBufL.assign(static_cast<size_t>(kBufSize), 0.0f);
        inBufR.assign(static_cast<size_t>(kBufSize), 0.0f);
        detBuf.assign(static_cast<size_t>(kBufSize), 0.0f);

        decim = std::max(1, static_cast<int>(std::round(sampleRate / 22050.0)));
        dsRate = sampleRate / static_cast<double>(decim);

        yinTauMax = std::clamp(static_cast<int>(std::ceil(dsRate / 52.0)), 32, 1024);
        yinW = yinTauMax + 4;
        yinSignal.assign(static_cast<size_t>(yinW + yinTauMax + 4), 0.0f);
        yinDiff.assign(static_cast<size_t>(yinTauMax + 2), 0.0f);
        yinCmndf.assign(static_cast<size_t>(yinTauMax + 2), 1.0f);

        hopSize = std::max(32, static_cast<int>(std::round(sampleRate * 0.004)));
        hopSec = static_cast<float>(hopSize) / static_cast<float>(sampleRate);

        liveDelaySamples = std::max(256, static_cast<int>(std::round(sampleRate * 0.012)));
        studioDelaySamples = std::max(512, static_cast<int>(std::round(sampleRate * 0.025)));

        lpCoeff1800 = 1.0f - std::exp(static_cast<float>(-kTwoPi * 1800.0 / sampleRate));
        lpCoeff3200 = 1.0f - std::exp(static_cast<float>(-kTwoPi * 3200.0 / sampleRate));
        detRmsCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * 0.040));
        detGainCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * 0.025));
        paramCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * 0.010));
        sibAttackCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * 0.003));
        sibReleaseCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * 0.018));

        reset();
    }

    void reset() noexcept
    {
        std::fill(inBufL.begin(), inBufL.end(), 0.0f);
        std::fill(inBufR.begin(), inBufR.end(), 0.0f);
        std::fill(detBuf.begin(), detBuf.end(), 0.0f);

        writePos = 0;
        hopCounter = 0;

        baseDelay = studioDelaySamples;
        d1 = static_cast<double>(baseDelay);
        d2 = static_cast<double>(baseDelay);
        grainPhase = 0.0;
        targetPeriodSamples = sampleRate / 200.0;

        lpState1800 = 0.0f;
        lpState3200 = 0.0f;
        detRmsSq = 0.0f;
        detAssistGain = 1.0f;
        lfEnergyAcc = 0.0f;
        hfEnergyAcc = 0.0f;
        rawRmsAcc = 0.0f;

        histMidi.fill(60.0);
        histW.fill(0.0);
        histIdx = 0;
        histCount = 0;
        wasVoiced = false;
        prevRawMidi = 60.0;
        lastCenterMidi = 60.0;
        noteHoldSec = 0.0f;

        targetShiftSt = 0.0f;
        smoothedShiftSt = 0.0f;
        effRetuneMs = 18.0f;
        shiftSmoothCoeff = computeSmoothCoeff(18.0f);

        targetSibilant = 0.0f;
        smoothedSibilant = 0.0f;
        smoothedInGain = 1.0f;
        smoothedMix = 1.0f;
        smoothedOutGain = 1.0f;
        smoothedSibGain = 1.0f;
        lastTiltDb = 999.0;

        tiltL.reset();
        tiltR.reset();
        tiltL.setHighShelf(sampleRate, 1200.0, 0.0);
        tiltR.setHighShelf(sampleRate, 1200.0, 0.0);

        telemetry = {};
        telemetry.latencySamples = baseDelay;
    }

    int getLatencySamples(bool studioMode) const noexcept
    {
        return studioMode ? studioDelaySamples : liveDelaySamples;
    }

    Telemetry process(float* left, float* right, int numSamples, const Params& p) noexcept
    {
        const int desiredDelay = p.studioMode ? studioDelaySamples : liveDelaySamples;
        if (desiredDelay != baseDelay)
        {
            baseDelay = desiredDelay;
            d1 = static_cast<double>(baseDelay);
            d2 = static_cast<double>(baseDelay);
            grainPhase = 0.0;
        }
        telemetry.latencySamples = baseDelay;

        const float targetInGain = std::pow(10.0f, std::clamp(p.inputGainDb, -24.0f, 12.0f) / 20.0f);
        const float targetMix = std::clamp(p.mix, 0.0f, 1.0f);
        const float targetOutGain = std::pow(10.0f, std::clamp(p.outputGainDb, -24.0f, 12.0f) / 20.0f);
        const float targetSibGain = std::pow(10.0f, std::clamp(p.sibilantBalanceDb, -12.0f, 6.0f) / 20.0f);

        const double minD = 64.0;
        const double windowSpan = std::max(128.0, static_cast<double>(baseDelay - 64) * 0.9);
        const double maxD = static_cast<double>(baseDelay) + windowSpan;

        float blockInPeak = 0.0f;
        float blockOutPeak = 0.0f;

        for (int i = 0; i < numSamples; ++i)
        {
            smoothedInGain += paramCoeff * (targetInGain - smoothedInGain);

            const float rawL = left[i] * smoothedInGain;
            const float rawR = (right != nullptr) ? (right[i] * smoothedInGain) : rawL;
            const float mono = (right != nullptr) ? 0.5f * (rawL + rawR) : rawL;

            blockInPeak = std::max(blockInPeak, std::abs(rawL));
            if (right != nullptr)
                blockInPeak = std::max(blockInPeak, std::abs(rawR));

            const size_t wIdx = static_cast<size_t>(writePos);
            inBufL[wIdx] = rawL;
            inBufR[wIdx] = rawR;

            // Sibilant / breath high-vs-low energy tracking
            lpState1800 += lpCoeff1800 * (mono - lpState1800);
            lpState3200 += lpCoeff3200 * (mono - lpState3200);
            const float hp3200 = mono - lpState3200;
            const float rawSq = mono * mono;
            lfEnergyAcc += lpState1800 * lpState1800;
            hfEnergyAcc += hp3200 * hp3200;
            rawRmsAcc += rawSq;

            // Module 5: Detector Assist Only (never compresses audible output)
            detRmsSq += detRmsCoeff * (rawSq - detRmsSq);
            const float detRms = std::sqrt(std::max(detRmsSq, 1.0e-12f));
            float wantedDetGain = 1.0f;
            if (detRms > 0.00178f && smoothedSibilant < 0.5f)
                wantedDetGain = std::clamp(0.126f / detRms, 0.25f, 8.0f);
            detAssistGain += detGainCoeff * (wantedDetGain - detAssistGain);
            detBuf[wIdx] = mono * detAssistGain;

            ++hopCounter;
            if (hopCounter >= hopSize)
            {
                hopCounter = 0;
                analyzeFrame(p);
            }

            if (effRetuneMs <= 0.1f)
                smoothedShiftSt = targetShiftSt;
            else
                smoothedShiftSt += shiftSmoothCoeff * (targetShiftSt - smoothedShiftSt);

            const float sibCoeff = (targetSibilant > smoothedSibilant) ? sibAttackCoeff : sibReleaseCoeff;
            smoothedSibilant += sibCoeff * (targetSibilant - smoothedSibilant);

            smoothedMix += paramCoeff * (targetMix - smoothedMix);
            smoothedOutGain += paramCoeff * (targetOutGain - smoothedOutGain);
            smoothedSibGain += paramCoeff * (targetSibGain - smoothedSibGain);

            // Pitch-synchronous dual-grain variable delay shifter (TD-PSOLA style)
            const double ratio = std::pow(2.0, static_cast<double>(smoothedShiftSt) / 12.0);
            const double delta = 1.0 - ratio;
            const double phaseRate = std::abs(delta) / windowSpan;

            d1 += delta;
            d2 += delta;

            const double prevPhase = grainPhase;
            grainPhase += phaseRate;
            const double safePeriod = std::clamp(targetPeriodSamples, 16.0, std::max(16.0, 0.5 * (maxD - minD)));

            if (grainPhase >= 1.0)
            {
                grainPhase -= 1.0;
                const double idealD1 = (delta >= 0.0) ? (static_cast<double>(baseDelay) - 0.45 * windowSpan)
                                                      : (static_cast<double>(baseDelay) + 0.45 * windowSpan);
                d1 = snapInPhase(d2, idealD1, safePeriod, minD, maxD);
            }
            else if (prevPhase < 0.5 && grainPhase >= 0.5)
            {
                const double idealD2 = (delta >= 0.0) ? (static_cast<double>(baseDelay) - 0.45 * windowSpan)
                                                      : (static_cast<double>(baseDelay) + 0.45 * windowSpan);
                d2 = snapInPhase(d1, idealD2, safePeriod, minD, maxD);
            }

            d1 = std::clamp(d1, minD, maxD);
            d2 = std::clamp(d2, minD, maxD);

            double phase2 = grainPhase + 0.5;
            if (phase2 >= 1.0)
                phase2 -= 1.0;

            const float w1 = 0.5f * (1.0f - std::cos(static_cast<float>(kTwoPi * grainPhase)));
            const float w2 = 0.5f * (1.0f - std::cos(static_cast<float>(kTwoPi * phase2)));

            const float shiftedL = tiltL.process(w1 * readCubic(inBufL, d1) + w2 * readCubic(inBufL, d2));
            const size_t dryIdx = static_cast<size_t>((writePos - baseDelay) & kBufMask);
            const float dryL = inBufL[dryIdx];

            const float wetL = (1.0f - smoothedSibilant) * shiftedL
                             + smoothedSibilant * (dryL * smoothedSibGain);

            const float outL = p.bypass ? dryL
                                        : ((1.0f - smoothedMix) * dryL + smoothedMix * wetL) * smoothedOutGain;
            left[i] = outL;
            blockOutPeak = std::max(blockOutPeak, std::abs(outL));

            if (right != nullptr)
            {
                const float shiftedR = tiltR.process(w1 * readCubic(inBufR, d1) + w2 * readCubic(inBufR, d2));
                const float dryR = inBufR[dryIdx];
                const float wetR = (1.0f - smoothedSibilant) * shiftedR
                                 + smoothedSibilant * (dryR * smoothedSibGain);
                const float outR = p.bypass ? dryR
                                            : ((1.0f - smoothedMix) * dryR + smoothedMix * wetR) * smoothedOutGain;
                right[i] = outR;
                blockOutPeak = std::max(blockOutPeak, std::abs(outR));
            }

            writePos = (writePos + 1) & kBufMask;
        }

        telemetry.shiftCents = smoothedShiftSt * 100.0f;
        telemetry.sibilant = smoothedSibilant;
        telemetry.outputMidi = (telemetry.detectedMidi >= 0.0f) ? (telemetry.detectedMidi + smoothedShiftSt) : -1.0f;
        telemetry.inputPeak = blockInPeak;
        telemetry.outputPeak = blockOutPeak;
        return telemetry;
    }

private:
    static constexpr int kBufSize = 32768;
    static constexpr int kBufMask = kBufSize - 1;
    static constexpr int kMaxHistory = 8;

    inline float readCubic(const std::vector<float>& buf, double delay) const noexcept
    {
        const double rp = static_cast<double>(writePos) - delay;
        const int i1 = static_cast<int>(std::floor(rp));
        const float frac = static_cast<float>(rp - static_cast<double>(i1));

        const float y0 = buf[static_cast<size_t>((i1 - 1) & kBufMask)];
        const float y1 = buf[static_cast<size_t>( i1      & kBufMask)];
        const float y2 = buf[static_cast<size_t>((i1 + 1) & kBufMask)];
        const float y3 = buf[static_cast<size_t>((i1 + 2) & kBufMask)];

        const float c0 = y1;
        const float c1 = 0.5f * (y2 - y0);
        const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * frac + c2) * frac + c1) * frac + c0;
    }

    static inline double snapInPhase(double refDelay, double idealDelay, double period, double minD, double maxD) noexcept
    {
        double snapped = refDelay + std::round((idealDelay - refDelay) / period) * period;
        for (int k = 0; k < 12 && snapped < minD; ++k) snapped += period;
        for (int k = 0; k < 12 && snapped > maxD; ++k) snapped -= period;
        return std::clamp(snapped, minD, maxD);
    }

    inline float computeSmoothCoeff(float ms) const noexcept
    {
        if (ms <= 0.1f)
            return 1.0f;
        return 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * (static_cast<double>(ms) * 0.001)));
    }

    void analyzeFrame(const Params& p) noexcept
    {
        const float invHop = 1.0f / static_cast<float>(hopSize);
        const float rawRms = std::sqrt(std::max(rawRmsAcc * invHop, 1.0e-12f));
        const float hfMean = hfEnergyAcc * invHop;
        const float lfMean = lfEnergyAcc * invHop;
        const float hfRatio = hfMean / (hfMean + lfMean + 1.0e-12f);

        rawRmsAcc = 0.0f;
        hfEnergyAcc = 0.0f;
        lfEnergyAcc = 0.0f;
        telemetry.inputRms = rawRms;

        double minHz = 100.0, maxHz = 850.0;
        switch (p.inputType)
        {
            case 0: minHz = 160.0; maxHz = 1200.0; break;
            case 1: minHz = 100.0; maxHz = 850.0;  break;
            case 2: minHz = 65.0;  maxHz = 500.0;  break;
            case 3: minHz = 55.0;  maxHz = 1200.0; break;
            default: break;
        }

        const int tauMin = std::clamp(static_cast<int>(std::floor(dsRate / maxHz)), 2, yinTauMax - 2);
        const int tauMax = std::clamp(static_cast<int>(std::ceil(dsRate / minHz)), tauMin + 2, yinTauMax);
        const int totalDecim = yinW + tauMax + 1;
        const int startBack = totalDecim * decim;

        for (int i = 0; i < totalDecim; ++i)
        {
            float acc = 0.0f;
            const int baseIdx = writePos - startBack + i * decim;
            for (int d = 0; d < decim; ++d)
                acc += detBuf[static_cast<size_t>((baseIdx + d) & kBufMask)];
            yinSignal[static_cast<size_t>(i)] = acc / static_cast<float>(decim);
        }

        yinDiff[0] = 0.0f;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            float sum = 0.0f;
            const size_t t = static_cast<size_t>(tau);
            for (int j = 0; j < yinW; ++j)
            {
                const float diff = yinSignal[static_cast<size_t>(j)] - yinSignal[static_cast<size_t>(j) + t];
                sum += diff * diff;
            }
            yinDiff[t] = sum;
        }

        yinCmndf[0] = 1.0f;
        float runningSum = 0.0f;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            const size_t t = static_cast<size_t>(tau);
            runningSum += yinDiff[t];
            yinCmndf[t] = (runningSum > 1.0e-12f) ? (yinDiff[t] * static_cast<float>(tau) / runningSum) : 1.0f;
        }

        const float threshold = 0.08f + 0.24f * std::clamp(p.tracking, 0.0f, 1.0f);
        int bestTau = -1;
        for (int tau = tauMin; tau <= tauMax; ++tau)
        {
            if (yinCmndf[static_cast<size_t>(tau)] < threshold)
            {
                while (tau + 1 <= tauMax && yinCmndf[static_cast<size_t>(tau + 1)] < yinCmndf[static_cast<size_t>(tau)])
                    ++tau;
                bestTau = tau;
                break;
            }
        }

        if (bestTau < 0)
        {
            bestTau = tauMin;
            float minVal = yinCmndf[static_cast<size_t>(tauMin)];
            for (int tau = tauMin + 1; tau <= tauMax; ++tau)
            {
                if (yinCmndf[static_cast<size_t>(tau)] < minVal)
                {
                    minVal = yinCmndf[static_cast<size_t>(tau)];
                    bestTau = tau;
                }
            }
        }

        const float clarity = std::clamp(1.0f - yinCmndf[static_cast<size_t>(bestTau)], 0.0f, 1.0f);
        double interpTau = static_cast<double>(bestTau);
        if (bestTau > 1 && bestTau < tauMax)
        {
            const double s0 = static_cast<double>(yinCmndf[static_cast<size_t>(bestTau - 1)]);
            const double s1 = static_cast<double>(yinCmndf[static_cast<size_t>(bestTau)]);
            const double s2 = static_cast<double>(yinCmndf[static_cast<size_t>(bestTau + 1)]);
            const double denom = 2.0 * (2.0 * s1 - s2 - s0);
            if (std::abs(denom) > 1.0e-9)
                interpTau += std::clamp((s2 - s0) / denom, -0.5, 0.5);
        }

        const double f0 = dsRate / std::max(interpTau, 2.0);
        const bool isSilent = (rawRms < 0.00178f);
        const bool isSibilant = !isSilent && ((hfRatio > 0.48f) || (clarity < (1.0f - threshold) && hfRatio > 0.24f));
        const bool isVoiced = !isSilent && !isSibilant
                            && (clarity >= std::max(0.45f, 1.0f - threshold * 1.15f))
                            && (f0 >= minHz * 0.9) && (f0 <= maxHz * 1.1);

        if (isSibilant)
        {
            targetSibilant = 1.0f;
            wasVoiced = false;
            telemetry.detectedMidi = -1.0f;
            telemetry.targetMidi = -1.0f;
            telemetry.outputMidi = -1.0f;
            telemetry.centsError = 0.0f;
            telemetry.humanizeActivity = 0.0f;
            telemetry.flexActivity = 0.0f;
            return;
        }

        if (isSilent)
        {
            targetSibilant = 0.0f;
            wasVoiced = false;
            noteHoldSec = 0.0f;
            histCount = 0;
            targetShiftSt = 0.0f;
            telemetry.detectedMidi = -1.0f;
            telemetry.targetMidi = -1.0f;
            telemetry.outputMidi = -1.0f;
            telemetry.centsError = 0.0f;
            telemetry.humanizeActivity = 0.0f;
            telemetry.flexActivity = 0.0f;
            return;
        }

        if (!isVoiced)
        {
            targetSibilant = 0.65f;
            telemetry.humanizeActivity = 0.0f;
            telemetry.flexActivity = 0.0f;
            return;
        }

        targetSibilant = 0.0f;
        targetPeriodSamples = std::clamp(sampleRate / f0, 16.0, sampleRate / 50.0);

        const double refHz = 440.0 * std::pow(2.0, static_cast<double>(p.detuneCents) / 1200.0);
        const double rawMidi = 69.0 + 12.0 * std::log2(f0 / refHz);

        if (!wasVoiced || std::abs(rawMidi - lastCenterMidi) > 0.75)
        {
            histCount = 0;
            noteHoldSec = 0.0f;
        }
        else
        {
            noteHoldSec += hopSec;
        }

        const double deriv = wasVoiced ? std::abs(rawMidi - prevRawMidi) / static_cast<double>(hopSec) : 0.0;
        const double stabW = 1.0 / (1.0 + 0.08 * deriv);
        const double rmsW = std::clamp(static_cast<double>(rawRms) / 0.15, 0.05, 1.0);
        const double frameW = std::max(0.01, static_cast<double>(clarity) * rmsW * stabW);

        histMidi[static_cast<size_t>(histIdx)] = rawMidi;
        histW[static_cast<size_t>(histIdx)] = frameW;
        histIdx = (histIdx + 1) % kMaxHistory;
        if (histCount < kMaxHistory)
            ++histCount;

        const int maxWin = p.studioMode ? 8 : 4;
        const int useCount = std::min(histCount, maxWin);
        double wSum = 0.0;
        double mSum = 0.0;
        for (int k = 0; k < useCount; ++k)
        {
            const int idx = (histIdx - 1 - k + kMaxHistory) % kMaxHistory;
            const double w = histW[static_cast<size_t>(idx)];
            mSum += histMidi[static_cast<size_t>(idx)] * w;
            wSum += w;
        }

        const double pitchCenterMidi = (wSum > 1.0e-9) ? (mSum / wSum) : rawMidi;
        const double targetMidi = quantizer.quantize(pitchCenterMidi, p.key, p.scale);

        const double absErrCents = std::abs(pitchCenterMidi - targetMidi) * 100.0;
        const double s = std::clamp(absErrCents / 50.0, 0.0, 1.0);
        const double smoothCurve = s * s * (3.0 - 2.0 * s);
        const double flexFactor = (1.0 - static_cast<double>(p.flexTune))
                                + static_cast<double>(p.flexTune) * smoothCurve;

        const double driftCorrection = (targetMidi - pitchCenterMidi) * flexFactor;
        const double fastVibrato = rawMidi - pitchCenterMidi;
        const double vibCorrection = -fastVibrato * (1.0 - static_cast<double>(p.vibratoPreserve));
        const double desiredShift = driftCorrection + vibCorrection;

        const float attackRelax = (noteHoldSec < 0.045f)
            ? (1.0f + 2.5f * p.humanize * (1.0f - noteHoldSec / 0.045f)) : 1.0f;
        const float sustainRelax = (noteHoldSec > 0.12f)
            ? (1.0f + 2.0f * p.humanize * std::min(1.0f, (noteHoldSec - 0.12f) / 0.25f)) : 1.0f;

        effRetuneMs = p.retuneMs * attackRelax * sustainRelax;
        shiftSmoothCoeff = computeSmoothCoeff(effRetuneMs);
        targetShiftSt = static_cast<float>(std::clamp(desiredShift, -12.0, 12.0));

        const double factor = (smoothedShiftSt >= 0.0f) ? static_cast<double>(p.formantUp)
                                                        : static_cast<double>(p.formantDown);
        const double tiltDb = std::clamp(-0.35 * static_cast<double>(smoothedShiftSt) * factor, -6.0, 6.0);
        if (std::abs(tiltDb - lastTiltDb) > 0.05)
        {
            tiltL.setHighShelf(sampleRate, 1200.0, tiltDb);
            tiltR.setHighShelf(sampleRate, 1200.0, tiltDb);
            lastTiltDb = tiltDb;
        }

        wasVoiced = true;
        prevRawMidi = rawMidi;
        lastCenterMidi = pitchCenterMidi;

        telemetry.detectedMidi = static_cast<float>(rawMidi);
        telemetry.targetMidi = static_cast<float>(targetMidi);
        telemetry.centsError = static_cast<float>((rawMidi - targetMidi) * 100.0);
        telemetry.humanizeActivity = (p.humanize > 0.01f)
            ? std::clamp((attackRelax * sustainRelax - 1.0f) * 0.65f, 0.0f, 1.0f) : 0.0f;
        telemetry.flexActivity = (p.flexTune > 0.01f && absErrCents > 0.5)
            ? std::clamp(static_cast<float>(static_cast<double>(p.flexTune) * (1.0 - smoothCurve)), 0.0f, 1.0f) : 0.0f;
    }

    ScaleQuantizer quantizer;
    SimpleBiquad tiltL, tiltR;
    Telemetry telemetry;

    double sampleRate = 44100.0;
    double dsRate = 22050.0;
    int decim = 2;
    int yinTauMax = 425;
    int yinW = 429;
    int hopSize = 176;
    float hopSec = 0.004f;

    int liveDelaySamples = 529;
    int studioDelaySamples = 1102;
    int baseDelay = 1102;

    std::vector<float> inBufL, inBufR, detBuf;
    std::vector<float> yinSignal, yinDiff, yinCmndf;

    int writePos = 0;
    int hopCounter = 0;

    double d1 = 1102.0;
    double d2 = 1102.0;
    double grainPhase = 0.0;
    double targetPeriodSamples = 220.0;

    float lpCoeff1800 = 0.1f, lpCoeff3200 = 0.1f;
    float lpState1800 = 0.0f, lpState3200 = 0.0f;
    float detRmsCoeff = 0.01f, detGainCoeff = 0.01f;
    float detRmsSq = 0.0f, detAssistGain = 1.0f;
    float lfEnergyAcc = 0.0f, hfEnergyAcc = 0.0f, rawRmsAcc = 0.0f;

    float paramCoeff = 0.01f;
    float sibAttackCoeff = 0.01f, sibReleaseCoeff = 0.01f;

    std::array<double, kMaxHistory> histMidi {};
    std::array<double, kMaxHistory> histW {};
    int histIdx = 0;
    int histCount = 0;
    bool wasVoiced = false;
    double prevRawMidi = 60.0;
    double lastCenterMidi = 60.0;
    float noteHoldSec = 0.0f;

    float targetShiftSt = 0.0f;
    float smoothedShiftSt = 0.0f;
    float effRetuneMs = 18.0f;
    float shiftSmoothCoeff = 0.01f;

    float targetSibilant = 0.0f;
    float smoothedSibilant = 0.0f;
    float smoothedInGain = 1.0f;
    float smoothedMix = 1.0f;
    float smoothedOutGain = 1.0f;
    float smoothedSibGain = 1.0f;
    double lastTiltDb = 999.0;
};
} // namespace kronoson
