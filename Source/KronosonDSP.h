#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#if defined(_MSC_VER)
 #pragma warning(push, 0)
#endif
#include <signalsmith-stretch.h>
#if defined(_MSC_VER)
 #pragma warning(pop)
#endif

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
    float formantUp = 1.0f;         // 0..1 directional formant preservation (upward)
    float formantDown = 0.5f;       // 0..1 directional formant preservation (downward)
    float mix = 1.0f;               // 0..1 dry/wet
    float outputGainDb = 0.0f;      // -24..+12 dB
    bool studioMode = true;         // false = Live (~23 ms), true = Studio (~46 ms)
    bool hardTune = false;          // momentary 0 ms SNAP mode (center knob button)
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
    float waveMin = 0.0f;           // waveform trough for Focus Mode display
    float waveMax = 0.0f;           // waveform crest for Focus Mode display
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

    void setLowPass(double sr, double freqHz, double q = 0.70710678) noexcept
    {
        const double w0 = kTwoPi * std::clamp(freqHz, 60.0, sr * 0.45) / sr;
        const double cosw = std::cos(w0);
        const double alpha = std::sin(w0) / (2.0 * std::max(0.1, q));

        const double b0 = (1.0 - cosw) * 0.5;
        const double b1 = 1.0 - cosw;
        const double b2 = (1.0 - cosw) * 0.5;
        const double a0 = 1.0 + alpha;
        const double a1 = -2.0 * cosw;
        const double a2 = 1.0 - alpha;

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
        sibDelayBuf.assign(static_cast<size_t>(kBufSize), 0.0f);

        // Anti-aliasing low-pass before YIN decimation (~22 kHz effective analysis rate)
        decim = std::max(1, static_cast<int>(std::round(sampleRate / 22050.0)));
        dsRate = sampleRate / static_cast<double>(decim);
        aaFilter.setLowPass(sampleRate, std::min(2600.0, dsRate * 0.35), 0.70710678);

        yinTauMax = std::clamp(static_cast<int>(std::ceil(dsRate / 52.0)), 32, 1024);
        yinW = yinTauMax + 4;
        yinSignal.assign(static_cast<size_t>(yinW + yinTauMax + 4), 0.0f);
        yinDiff.assign(static_cast<size_t>(yinTauMax + 2), 0.0f);
        yinCmndf.assign(static_cast<size_t>(yinTauMax + 2), 1.0f);

        hopSize = std::max(32, static_cast<int>(std::round(sampleRate * 0.004)));
        hopSec = static_cast<float>(hopSize) / static_cast<float>(sampleRate);

        // Pre-allocate dual Signalsmith Stretch instances (power-of-2 FFT windows for speed)
        const int srMult = std::max(1, static_cast<int>(std::lround(sampleRate / 44100.0)));
        const int liveBlock = 1024 * srMult;
        const int liveInterval = 256 * srMult;
        const int studioBlock = 2048 * srMult;
        const int studioInterval = 512 * srMult;

        stretchLive.configure(2, liveBlock, liveInterval, false);
        stretchStudio.configure(2, studioBlock, studioInterval, false);

        liveLatencySamples = std::clamp(stretchLive.inputLatency() + stretchLive.outputLatency(), 0, kBufSize - 256);
        studioLatencySamples = std::clamp(stretchStudio.inputLatency() + stretchStudio.outputLatency(), 0, kBufSize - 256);

        lpCoeff1800 = 1.0f - std::exp(static_cast<float>(-kTwoPi * 1800.0 / sampleRate));
        lpCoeff3200 = 1.0f - std::exp(static_cast<float>(-kTwoPi * 3200.0 / sampleRate));
        detRmsCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * 0.040));
        detGainCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * 0.025));
        paramCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * 0.010));
        sibAttackCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * 0.003));
        sibReleaseCoeff = 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * 0.020));

        reset();
    }

    void reset() noexcept
    {
        std::fill(inBufL.begin(), inBufL.end(), 0.0f);
        std::fill(inBufR.begin(), inBufR.end(), 0.0f);
        std::fill(detBuf.begin(), detBuf.end(), 0.0f);
        std::fill(sibDelayBuf.begin(), sibDelayBuf.end(), 0.0f);

        chunkInL.fill(0.0f);
        chunkInR.fill(0.0f);
        chunkOutL.fill(0.0f);
        chunkOutR.fill(0.0f);

        stretchLive.reset();
        stretchLive.setTransposeSemitones(0.0f);
        stretchLive.setFormantSemitones(0.0f, false);

        stretchStudio.reset();
        stretchStudio.setTransposeSemitones(0.0f);
        stretchStudio.setFormantSemitones(0.0f, false);

        aaFilter.reset();

        writePos = 0;
        hopCounter = 0;
        lastStudioMode = true;
        currentLatency = studioLatencySamples;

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
        lastF0Hz = 0.0;
        octaveHoldCount = 0;
        leapConfirmCount = 0;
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

        telemetry = {};
        telemetry.latencySamples = currentLatency;
    }

    int getLatencySamples(bool studioMode) const noexcept
    {
        return studioMode ? studioLatencySamples : liveLatencySamples;
    }

    Telemetry process(float* left, float* right, int numSamples, const Params& p) noexcept
    {
        if (p.studioMode != lastStudioMode)
        {
            lastStudioMode = p.studioMode;
            currentLatency = getLatencySamples(lastStudioMode);
            auto& nextStretch = lastStudioMode ? stretchStudio : stretchLive;
            nextStretch.reset();
            nextStretch.setTransposeSemitones(smoothedShiftSt);
            const float comp = (smoothedShiftSt >= 0.0f) ? p.formantUp : p.formantDown;
            nextStretch.setFormantSemitones(std::clamp(-smoothedShiftSt * comp, -12.0f, 12.0f), false);
            std::fill(sibDelayBuf.begin(), sibDelayBuf.end(), 0.0f);
        }

        auto& activeStretch = lastStudioMode ? stretchStudio : stretchLive;
        telemetry.latencySamples = currentLatency;

        const float targetInGain = std::pow(10.0f, std::clamp(p.inputGainDb, -24.0f, 12.0f) / 20.0f);
        const float targetMix = std::clamp(p.mix, 0.0f, 1.0f);
        const float targetOutGain = std::pow(10.0f, std::clamp(p.outputGainDb, -24.0f, 12.0f) / 20.0f);
        const float targetSibGain = std::pow(10.0f, std::clamp(p.sibilantBalanceDb, -12.0f, 6.0f) / 20.0f);

        float blockInPeak = 0.0f;
        float blockOutPeak = 0.0f;
        float blockWaveMin = 0.0f;
        float blockWaveMax = 0.0f;

        int offset = 0;
        while (offset < numSamples)
        {
            const int n = std::min(kMaxChunk, numSamples - offset);
            const int chunkStartPos = writePos;

            // 1) Input analysis, Detector Assist & ring-buffer capture
            for (int k = 0; k < n; ++k)
            {
                const int idx = offset + k;
                smoothedInGain += paramCoeff * (targetInGain - smoothedInGain);

                const float rawL = left[idx] * smoothedInGain;
                const float rawR = (right != nullptr) ? (right[idx] * smoothedInGain) : rawL;
                const float mono = (right != nullptr) ? 0.5f * (rawL + rawR) : rawL;

                blockInPeak = std::max(blockInPeak, std::abs(rawL));
                if (right != nullptr)
                    blockInPeak = std::max(blockInPeak, std::abs(rawR));

                if (mono < blockWaveMin) blockWaveMin = mono;
                if (mono > blockWaveMax) blockWaveMax = mono;

                const size_t wIdx = static_cast<size_t>(writePos);
                inBufL[wIdx] = rawL;
                inBufR[wIdx] = rawR;
                chunkInL[static_cast<size_t>(k)] = rawL;
                chunkInR[static_cast<size_t>(k)] = rawR;

                // Sibilant / breath high-vs-low energy tracking
                lpState1800 += lpCoeff1800 * (mono - lpState1800);
                lpState3200 += lpCoeff3200 * (mono - lpState3200);
                const float hp3200 = mono - lpState3200;
                const float rawSq = mono * mono;
                lfEnergyAcc += lpState1800 * lpState1800;
                hfEnergyAcc += hp3200 * hp3200;
                rawRmsAcc += rawSq;

                // Module 5: Detector Assist Only + Anti-Aliasing LPF (never colors audible audio)
                detRmsSq += detRmsCoeff * (rawSq - detRmsSq);
                const float detRms = std::sqrt(std::max(detRmsSq, 1.0e-12f));
                float wantedDetGain = 1.0f;
                if (detRms > 0.00178f && smoothedSibilant < 0.5f)
                    wantedDetGain = std::clamp(0.126f / detRms, 0.25f, 8.0f);
                detAssistGain += detGainCoeff * (wantedDetGain - detAssistGain);
                detBuf[wIdx] = aaFilter.process(mono * detAssistGain);

                ++hopCounter;
                if (hopCounter >= hopSize)
                {
                    hopCounter = 0;
                    analyzeFrame(p);
                }

                if (p.hardTune || effRetuneMs <= 0.1f)
                    smoothedShiftSt = targetShiftSt;
                else
                    smoothedShiftSt += shiftSmoothCoeff * (targetShiftSt - smoothedShiftSt);

                const float sibCoeff = (targetSibilant > smoothedSibilant) ? sibAttackCoeff : sibReleaseCoeff;
                smoothedSibilant += sibCoeff * (targetSibilant - smoothedSibilant);

                // Delay sibilant crossfade envelope to stay sample-aligned with Signalsmith output
                sibDelayBuf[wIdx] = smoothedSibilant;

                writePos = (writePos + 1) & kBufMask;
            }

            // 2) Spectral pitch shifting & directional formant preservation (Signalsmith Stretch)
            const float compFactor = (smoothedShiftSt >= 0.0f) ? p.formantUp : p.formantDown;
            const float formantSt = std::clamp(-smoothedShiftSt * compFactor, -12.0f, 12.0f);

            activeStretch.setTransposeSemitones(smoothedShiftSt);
            activeStretch.setFormantSemitones(formantSt, false);

            float* inPtrs[2]  = { chunkInL.data(),  chunkInR.data()  };
            float* outPtrs[2] = { chunkOutL.data(), chunkOutR.data() };
            activeStretch.process(inPtrs, n, outPtrs, n);

            // 3) Phase-aligned sibilant recombination, Mix & Output Gain
            for (int k = 0; k < n; ++k)
            {
                const int idx = offset + k;
                const int pos = (chunkStartPos + k) & kBufMask;
                const size_t alignedIdx = static_cast<size_t>((pos - currentLatency) & kBufMask);

                smoothedMix += paramCoeff * (targetMix - smoothedMix);
                smoothedOutGain += paramCoeff * (targetOutGain - smoothedOutGain);
                smoothedSibGain += paramCoeff * (targetSibGain - smoothedSibGain);

                const float sibMix = sibDelayBuf[alignedIdx];
                const float dryL = inBufL[alignedIdx];
                const float wetL = (1.0f - sibMix) * chunkOutL[static_cast<size_t>(k)]
                                 + sibMix * (dryL * smoothedSibGain);

                const float outL = p.bypass ? dryL
                                            : ((1.0f - smoothedMix) * dryL + smoothedMix * wetL) * smoothedOutGain;
                left[idx] = outL;
                blockOutPeak = std::max(blockOutPeak, std::abs(outL));

                if (right != nullptr)
                {
                    const float dryR = inBufR[alignedIdx];
                    const float wetR = (1.0f - sibMix) * chunkOutR[static_cast<size_t>(k)]
                                     + sibMix * (dryR * smoothedSibGain);
                    const float outR = p.bypass ? dryR
                                                : ((1.0f - smoothedMix) * dryR + smoothedMix * wetR) * smoothedOutGain;
                    right[idx] = outR;
                    blockOutPeak = std::max(blockOutPeak, std::abs(outR));
                }
            }

            offset += n;
        }

        telemetry.shiftCents = smoothedShiftSt * 100.0f;
        telemetry.sibilant = smoothedSibilant;
        telemetry.outputMidi = (telemetry.detectedMidi >= 0.0f) ? (telemetry.detectedMidi + smoothedShiftSt) : -1.0f;
        telemetry.inputPeak = blockInPeak;
        telemetry.outputPeak = blockOutPeak;
        telemetry.waveMin = blockWaveMin;
        telemetry.waveMax = blockWaveMax;
        return telemetry;
    }

private:
    static constexpr int kBufSize = 65536;
    static constexpr int kBufMask = kBufSize - 1;
    static constexpr int kMaxChunk = 64;
    static constexpr int kMaxHistory = 56; // ~224 ms at 4 ms hop (full vibrato cycle)

    inline float computeSmoothCoeff(float ms) const noexcept
    {
        if (ms <= 0.1f)
            return 1.0f;
        return 1.0f - std::exp(-1.0f / static_cast<float>(sampleRate * (static_cast<double>(ms) * 0.001)));
    }

    double refineTauParabolic(int bestTau, int tauMax) const noexcept
    {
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
        return interpTau;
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

        const bool isSilent = (rawRms < 0.00178f); // -55 dBFS noise floor
        if (isSilent)
        {
            targetSibilant = 0.0f;
            wasVoiced = false;
            lastF0Hz = 0.0;
            octaveHoldCount = 0;
            leapConfirmCount = 0;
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

        // Read pre-filtered (anti-aliased) mono detector stream
        for (int i = 0; i < totalDecim; ++i)
        {
            const int sampleIdx = (writePos - startBack + i * decim) & kBufMask;
            yinSignal[static_cast<size_t>(i)] = detBuf[static_cast<size_t>(sampleIdx)];
        }

        // YIN difference function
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

        // Cumulative Mean Normalized Difference Function (CMNDF)
        yinCmndf[0] = 1.0f;
        float runningSum = 0.0f;
        for (int tau = 1; tau <= tauMax; ++tau)
        {
            const size_t t = static_cast<size_t>(tau);
            runningSum += yinDiff[t];
            yinCmndf[t] = (runningSum > 1.0e-12f) ? (yinDiff[t] * static_cast<float>(tau) / runningSum) : 1.0f;
        }

        const float threshold = 0.08f + 0.22f * std::clamp(p.tracking, 0.0f, 1.0f);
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

        bool foundStrongDip = (bestTau >= 0);
        if (!foundStrongDip)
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

        float clarity = std::clamp(1.0f - yinCmndf[static_cast<size_t>(bestTau)], 0.0f, 1.0f);

        // Octave hysteresis: prevent sudden 12-semitone flips on harmonics / breathy notes
        if (wasVoiced && lastF0Hz > 40.0)
        {
            const double rawCandF0 = dsRate / std::max(static_cast<double>(bestTau), 2.0);
            const double octRatio = rawCandF0 / lastF0Hz;
            const bool looksLikeOctaveFlip = (octRatio > 1.82 && octRatio < 2.20)
                                          || (octRatio > 0.45 && octRatio < 0.55);
            if (looksLikeOctaveFlip)
            {
                const int prevTau = std::clamp(static_cast<int>(std::lround(dsRate / lastF0Hz)), tauMin, tauMax);
                int altTau = prevTau;
                float altMin = yinCmndf[static_cast<size_t>(prevTau)];
                const int lo = std::max(tauMin, prevTau - 6);
                const int hi = std::min(tauMax, prevTau + 6);
                for (int t = lo; t <= hi; ++t)
                {
                    if (yinCmndf[static_cast<size_t>(t)] < altMin)
                    {
                        altMin = yinCmndf[static_cast<size_t>(t)];
                        altTau = t;
                    }
                }

                const bool prevStillValid = (altMin < std::min(0.45f, yinCmndf[static_cast<size_t>(bestTau)] + 0.16f));
                if (prevStillValid || (octaveHoldCount < 3 && clarity < 0.90f))
                {
                    bestTau = altTau;
                    clarity = std::clamp(1.0f - altMin, 0.0f, 1.0f);
                    foundStrongDip = (altMin < 0.45f);
                    ++octaveHoldCount;
                }
                else
                {
                    octaveHoldCount = 0;
                }
            }
            else
            {
                octaveHoldCount = 0;
            }
        }

        const double interpTau = refineTauParabolic(bestTau, tauMax);
        const double f0 = dsRate / std::max(interpTau, 2.0);

        const bool isSibilant = (hfRatio > 0.62f)
                             || (hfRatio > 0.25f && clarity < (1.0f - threshold * 1.1f));
        const bool isVoiced = !isSibilant
                            && (foundStrongDip || clarity >= 0.58f)
                            && (clarity >= std::max(0.50f, 1.0f - threshold * 1.25f))
                            && (f0 >= minHz * 0.9) && (f0 <= maxHz * 1.1);

        if (isSibilant)
        {
            // Keep targetShiftSt frozen across sibilants so vowels exit cleanly without pitch blips
            targetSibilant = 1.0f;
            wasVoiced = false;
            leapConfirmCount = 0;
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
            // Unvoiced/breath frame: crossfade smoothly toward unshifted dry
            targetSibilant = 0.70f;
            telemetry.detectedMidi = -1.0f;
            telemetry.targetMidi = -1.0f;
            telemetry.outputMidi = -1.0f;
            telemetry.centsError = 0.0f;
            telemetry.humanizeActivity = 0.0f;
            telemetry.flexActivity = 0.0f;
            return;
        }

        targetSibilant = 0.0f;
        lastF0Hz = f0;

        const double refHz = 440.0 * std::pow(2.0, static_cast<double>(p.detuneCents) / 1200.0);
        const double rawMidi = 69.0 + 12.0 * std::log2(f0 / refHz);

        // Reset ~200 ms Pitch Center window only on genuine note onset / melodic leap
        if (!wasVoiced)
        {
            histCount = 0;
            noteHoldSec = 0.0f;
            leapConfirmCount = 0;
        }
        else if (std::abs(rawMidi - lastCenterMidi) > 0.75)
        {
            ++leapConfirmCount;
            if (leapConfirmCount >= 2 || std::abs(rawMidi - lastCenterMidi) > 1.8)
            {
                histCount = 0;
                noteHoldSec = 0.0f;
                leapConfirmCount = 0;
            }
        }
        else
        {
            leapConfirmCount = 0;
            noteHoldSec += hopSec;
        }

        const double deriv = wasVoiced ? std::abs(rawMidi - prevRawMidi) / static_cast<double>(hopSec) : 0.0;
        const double stabW = 1.0 / (1.0 + 0.06 * deriv);
        const double rmsW = std::clamp(static_cast<double>(rawRms) / 0.15, 0.08, 1.0);
        const double frameW = std::max(0.01, static_cast<double>(clarity) * rmsW * stabW);

        histMidi[static_cast<size_t>(histIdx)] = rawMidi;
        histW[static_cast<size_t>(histIdx)] = frameW;
        histIdx = (histIdx + 1) % kMaxHistory;
        if (histCount < kMaxHistory)
            ++histCount;

        // Long vibrato-aware Pitch Center window (~208 ms Studio / ~144 ms Live, zero extra latency)
        const int maxWin = p.studioMode ? 52 : 36;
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

        if (p.hardTune)
        {
            // Instant 0 ms SNAP mode (preserves user's stored Retune/Humanize/Flex settings)
            effRetuneMs = 0.0f;
            shiftSmoothCoeff = 1.0f;
            targetShiftSt = static_cast<float>(std::clamp(targetMidi - rawMidi, -12.0, 12.0));
            telemetry.humanizeActivity = 0.0f;
            telemetry.flexActivity = 0.0f;
        }
        else
        {
            // Nonlinear Flex-Tune curve
            const double absErrCents = std::abs(pitchCenterMidi - targetMidi) * 100.0;
            const double s = std::clamp(absErrCents / 50.0, 0.0, 1.0);
            const double smoothCurve = s * s * (3.0 - 2.0 * s);
            const double flexFactor = (1.0 - static_cast<double>(p.flexTune))
                                    + static_cast<double>(p.flexTune) * smoothCurve;

            // True separation of slow Pitch Drift vs. fast Vibrato (~4.5–7 Hz)
            const double driftCorrection = (targetMidi - pitchCenterMidi) * flexFactor;
            const double fastVibrato = rawMidi - pitchCenterMidi;
            const double vibCorrection = -fastVibrato * (1.0 - static_cast<double>(p.vibratoPreserve));
            const double desiredShift = driftCorrection + vibCorrection;

            // Humanize: relaxes scoop attacks (<45 ms) and long sustained notes (>120 ms)
            const float attackRelax = (noteHoldSec < 0.045f)
                ? (1.0f + 2.5f * p.humanize * (1.0f - noteHoldSec / 0.045f)) : 1.0f;
            const float sustainRelax = (noteHoldSec > 0.12f)
                ? (1.0f + 2.0f * p.humanize * std::min(1.0f, (noteHoldSec - 0.12f) / 0.25f)) : 1.0f;

            effRetuneMs = p.retuneMs * attackRelax * sustainRelax;
            shiftSmoothCoeff = computeSmoothCoeff(effRetuneMs);
            targetShiftSt = static_cast<float>(std::clamp(desiredShift, -12.0, 12.0));

            telemetry.humanizeActivity = (p.humanize > 0.01f)
                ? std::clamp((attackRelax * sustainRelax - 1.0f) * 0.65f, 0.0f, 1.0f) : 0.0f;
            telemetry.flexActivity = (p.flexTune > 0.01f && absErrCents > 0.5)
                ? std::clamp(static_cast<float>(static_cast<double>(p.flexTune) * (1.0 - smoothCurve)), 0.0f, 1.0f) : 0.0f;
        }

        wasVoiced = true;
        prevRawMidi = rawMidi;
        lastCenterMidi = pitchCenterMidi;

        telemetry.detectedMidi = static_cast<float>(rawMidi);
        telemetry.targetMidi = static_cast<float>(targetMidi);
        telemetry.centsError = static_cast<float>((rawMidi - targetMidi) * 100.0);
    }

    ScaleQuantizer quantizer;
    SimpleBiquad aaFilter;
    signalsmith::stretch::SignalsmithStretch<float> stretchLive;
    signalsmith::stretch::SignalsmithStretch<float> stretchStudio;
    Telemetry telemetry;

    double sampleRate = 44100.0;
    double dsRate = 22050.0;
    int decim = 2;
    int yinTauMax = 425;
    int yinW = 429;
    int hopSize = 176;
    float hopSec = 0.004f;

    int liveLatencySamples = 1024;
    int studioLatencySamples = 2048;
    int currentLatency = 2048;
    bool lastStudioMode = true;

    std::vector<float> inBufL, inBufR, detBuf, sibDelayBuf;
    std::vector<float> yinSignal, yinDiff, yinCmndf;

    std::array<float, kMaxChunk> chunkInL {};
    std::array<float, kMaxChunk> chunkInR {};
    std::array<float, kMaxChunk> chunkOutL {};
    std::array<float, kMaxChunk> chunkOutR {};

    int writePos = 0;
    int hopCounter = 0;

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
    double lastF0Hz = 0.0;
    int octaveHoldCount = 0;
    int leapConfirmCount = 0;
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
};
} // namespace kronoson
