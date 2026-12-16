#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <array>
#include <cstddef>

class LivePitchEngine
{
public:
    enum VocalRange { Soprano = 0, AltoTenor = 1, LowMale = 2 };

    void prepare(double sampleRate, int /*maxBlockSize*/)
    {
        fs = (sampleRate > 0.0) ? sampleRate : 48000.0;

        // Ventana de 1024 muestras: precision total desde ~65 Hz (C2) hasta 1200 Hz
        // Hop cada 64 muestras (~1.33 ms a 48kHz): respuesta Live instantanea
        analysisSize = 1024;
        analysisBuf.assign(static_cast<size_t>(analysisSize), 0.0f);
        yinBuf.assign(static_cast<size_t>(analysisSize / 2), 0.0f);
        writePos = 0;
        hopCounter = 0;

        delaySize = 8192;
        delayBuf.assign(static_cast<size_t>(delaySize), 0.0f);
        delayWrite = 0;
        phase = 0.0f;

        hpState = 0.0f;
        lpState = 0.0f;
        lastInput = 0.0f;
        formantState1 = 0.0f;

        detectedMidi = 63.0f;
        centerPitchMidi = 63.0f;
        smoothedPitchMidi = 63.0f;
        lastTargetNote = 63;
        detectedPeriodSamples = 200.0f;
        currentCentsError = 0.0f;
        currentVibratoOffset = 0.0f;
        voicedConfidence = 0.0f;
        wasVoiced = false;
        noteHoldSamples = 0;
        currentPitchRatio = 1.0f;

        resetAutoKey();
    }

    void resetAutoKey()
    {
        pitchClassHist.fill(0.0f);
        autoKeyTotalWeight = 0.0f;
    }

    struct Params
    {
        float retuneSpeedMs = 30.0f;
        float humanize = 0.50f;
        float flexTune = 0.30f;
        float vibratoPreserve = 1.0f;
        float vibratoCutBoost = 0.0f;
        float transposeSt = 0.0f;
        float formantSt = 0.0f;
        int vocalRange = AltoTenor;
        bool classicMode = false;
        bool autoKeyListening = false;
        std::array<bool, 12> activeNotes = { true,true,true,true,true,true,true,true,true,true,true,true };
    };

    struct AutoKeyResult
    {
        bool ready = false;
        int keyRoot = 0;
        int scaleType = 1;
    };

    AutoKeyResult getAutoKeyEstimate() const
    {
        AutoKeyResult res;
        if (autoKeyTotalWeight < 45.0f)
            return res;

        static constexpr std::array<float, 12> majorProfile = {
            6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f, 2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f
        };
        static constexpr std::array<float, 12> minorProfile = {
            6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f, 2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f
        };

        float bestScore = -1e9f;
        int bestKey = 0;
        int bestScale = 1;

        for (int root = 0; root < 12; ++root)
        {
            float scoreMaj = 0.0f;
            float scoreMin = 0.0f;
            for (int i = 0; i < 12; ++i)
            {
                const float w = pitchClassHist[static_cast<size_t>((root + i) % 12)];
                scoreMaj += w * majorProfile[static_cast<size_t>(i)];
                scoreMin += w * minorProfile[static_cast<size_t>(i)];
            }
            if (scoreMaj > bestScore)
            {
                bestScore = scoreMaj;
                bestKey = root;
                bestScale = 1;
            }
            if (scoreMin > bestScore)
            {
                bestScore = scoreMin;
                bestKey = root;
                bestScale = 2;
            }
        }

        res.ready = true;
        res.keyRoot = bestKey;
        res.scaleType = bestScale;
        return res;
    }

    float processSample(float input, const Params& p)
    {
        const float hpAlpha = 0.990f;
        const float lpAlpha = 0.16f;
        hpState = hpAlpha * (hpState + input - lastInput);
        lastInput = input;
        lpState += lpAlpha * (hpState - lpState);

        analysisBuf[static_cast<size_t>(writePos)] = lpState;
        writePos = (writePos + 1) % analysisSize;

        delayBuf[static_cast<size_t>(delayWrite)] = input;

        if (++hopCounter >= 64)
        {
            hopCounter = 0;
            detectPitchYIN(p);
            updateTargetNote(p);
        }

        float targetRatio = 1.0f;
        if (voicedConfidence > 0.70f)
        {
            noteHoldSamples++;
            const float targetMidi = static_cast<float>(lastTargetNote) + p.transposeSt;

            const float holdMs = (static_cast<float>(noteHoldSamples) * 1000.0f) / static_cast<float>(fs);
            const float vibGate = std::clamp((holdMs - 35.0f) / 45.0f, 0.0f, 1.0f);

            const float rawVibrato = std::clamp(detectedMidi - centerPitchMidi, -0.65f, 0.65f);
            currentVibratoOffset = rawVibrato * vibGate;

            const float vibScale = p.vibratoPreserve * std::max(0.0f, 1.0f + p.vibratoCutBoost);
            const float vibratoComponent = currentVibratoOffset * vibScale;

            const float desiredMidi = targetMidi + vibratoComponent;

            const float diff = desiredMidi - detectedMidi;
            const float flexFactor = 1.0f - (p.flexTune * std::min(0.85f, std::abs(diff) * 0.35f));
            const float correctedMidi = detectedMidi + diff * flexFactor;

            const float sustainFactor = std::clamp((holdMs - 80.0f) / 250.0f, 0.0f, 1.0f);
            const float effectiveMs = p.classicMode
                ? std::max(0.8f, p.retuneSpeedMs * 0.55f)
                : std::max(1.0f, p.retuneSpeedMs * (1.0f + p.humanize * 0.9f * sustainFactor));

            const float alpha = 1.0f - std::exp(-1.0f / (effectiveMs * 0.001f * static_cast<float>(fs)));
            smoothedPitchMidi += alpha * (correctedMidi - smoothedPitchMidi);

            const float shiftSt = std::clamp(smoothedPitchMidi - detectedMidi, -12.0f, 12.0f);
            targetRatio = std::pow(2.0f, shiftSt / 12.0f);
            currentCentsError = (detectedMidi - static_cast<float>(lastTargetNote)) * 100.0f;
            wasVoiced = true;
        }
        else
        {
            wasVoiced = false;
            noteHoldSamples = 0;
            currentCentsError *= 0.94f;
            currentVibratoOffset *= 0.92f;
        }

        currentPitchRatio += 0.02f * (targetRatio - currentPitchRatio);

        const float windowLen = std::clamp(detectedPeriodSamples * 2.0f, 160.0f, 1100.0f);
        const float delta = (1.0f - currentPitchRatio) / windowLen;
        phase += delta;
        if (phase >= 1.0f) phase -= 1.0f;
        if (phase < 0.0f)  phase += 1.0f;

        float phaseB = phase + 0.5f;
        if (phaseB >= 1.0f) phaseB -= 1.0f;

        const float readA = readDelay(phase * windowLen);
        const float readB = readDelay(phaseB * windowLen);

        const float gainA = 0.5f * (1.0f - std::cos(2.0f * 3.14159265f * phase));
        const float gainB = 0.5f * (1.0f - std::cos(2.0f * 3.14159265f * phaseB));
        float out = (readA * gainA) + (readB * gainB);

        if (std::abs(p.formantSt) > 0.05f)
            out = applyFormantTilt(out, p.formantSt);

        delayWrite = (delayWrite + 1) % delaySize;
        return out;
    }

    int   getCurrentNoteMidi() const { return lastTargetNote; }
    float getCentsError() const      { return currentCentsError; }
    float getVibratoOffset() const   { return currentVibratoOffset; }
    bool  isVoiced() const           { return voicedConfidence > 0.70f; }

private:
    double fs = 48000.0;
    int analysisSize = 1024, writePos = 0, hopCounter = 0;
    std::vector<float> analysisBuf, yinBuf;

    int delaySize = 8192, delayWrite = 0;
    float phase = 0.0f;
    std::vector<float> delayBuf;

    float hpState = 0.0f, lpState = 0.0f, lastInput = 0.0f;
    float formantState1 = 0.0f;

    float detectedMidi = 63.0f, centerPitchMidi = 63.0f, smoothedPitchMidi = 63.0f;
    float detectedPeriodSamples = 200.0f;
    float currentPitchRatio = 1.0f;
    int   lastTargetNote = 63;
    float currentCentsError = 0.0f, currentVibratoOffset = 0.0f, voicedConfidence = 0.0f;
    bool  wasVoiced = false;
    int   noteHoldSamples = 0;

    std::array<float, 12> pitchClassHist{};
    float autoKeyTotalWeight = 0.0f;

    float readDelay(float delaySamples) const
    {
        float readPos = static_cast<float>(delayWrite) - delaySamples;
        while (readPos < 0.0f) readPos += static_cast<float>(delaySize);
        const int i0 = static_cast<int>(readPos) % delaySize;
        const int i1 = (i0 + 1) % delaySize;
        const float frac = readPos - std::floor(readPos);
        return delayBuf[static_cast<size_t>(i0)] * (1.0f - frac) + delayBuf[static_cast<size_t>(i1)] * frac;
    }

    float applyFormantTilt(float x, float formantSt)
    {
        const float norm = formantSt / 12.0f;
        const float cutoff = (norm > 0.0f) ? 0.24f : 0.11f;
        formantState1 += cutoff * (x - formantState1);
        const float high = x - formantState1;
        const float low  = formantState1;
        return x + (high * norm * 0.48f) - (low * norm * 0.28f);
    }

    void detectPitchYIN(const Params& p)
    {
        float rms = 0.0f;
        for (float s : analysisBuf) rms += s * s;
        rms = std::sqrt(rms / static_cast<float>(analysisSize));
        if (rms < 0.004f)
        {
            voicedConfidence *= 0.55f;
            return;
        }

        const int half = analysisSize / 2;
        double minHz = 82.0, maxHz = 950.0;
        if (p.vocalRange == Soprano)      { minHz = 165.0; maxHz = 1200.0; }
        else if (p.vocalRange == LowMale) { minHz = 65.0;  maxHz = 520.0;  }

        const int minTau = std::max(2, static_cast<int>(fs / maxHz));
        const int maxTau = std::min(half - 2, static_cast<int>(fs / minHz));

        const int calcLimit = std::min(half, maxTau + 2);
        std::fill(yinBuf.begin(), yinBuf.begin() + calcLimit, 0.0f);

        for (int tau = 1; tau < calcLimit; ++tau)
        {
            float sum = 0.0f;
            for (int i = 0; i < half; ++i)
            {
                const int idx1 = (writePos + i) % analysisSize;
                const int idx2 = (writePos + i + tau) % analysisSize;
                const float d = analysisBuf[static_cast<size_t>(idx1)] - analysisBuf[static_cast<size_t>(idx2)];
                sum += d * d;
            }
            yinBuf[static_cast<size_t>(tau)] = sum;
        }

        yinBuf[0] = 1.0f;
        float runningSum = 0.0f;
        for (int tau = 1; tau < calcLimit; ++tau)
        {
            const auto t = static_cast<size_t>(tau);
            runningSum += yinBuf[t];
            yinBuf[t] *= static_cast<float>(tau) / (runningSum + 1e-9f);
        }

        int bestTau = -1;
        float minVal = 1.0f;
        const float yinThreshold = 0.20f;

        for (int tau = minTau; tau <= maxTau; ++tau)
        {
            const auto t = static_cast<size_t>(tau);
            if (yinBuf[t] < yinThreshold)
            {
                while (tau + 1 <= maxTau && yinBuf[static_cast<size_t>(tau + 1)] < yinBuf[static_cast<size_t>(tau)])
                    ++tau;
                bestTau = tau;
                minVal = yinBuf[static_cast<size_t>(tau)];
                break;
            }
        }

        if (bestTau < 0)
        {
            for (int tau = minTau; tau <= maxTau; ++tau)
            {
                const auto t = static_cast<size_t>(tau);
                if (yinBuf[t] < minVal)
                {
                    minVal = yinBuf[t];
                    bestTau = tau;
                }
            }
        }

        if (bestTau > minTau && bestTau < maxTau && minVal < 0.28f)
        {
            const float y0 = yinBuf[static_cast<size_t>(bestTau - 1)];
            const float y1 = yinBuf[static_cast<size_t>(bestTau)];
            const float y2 = yinBuf[static_cast<size_t>(bestTau + 1)];
            const float denom = (y0 - 2.0f * y1 + y2);
            const float shift = (std::abs(denom) > 1e-6f) ? 0.5f * (y0 - y2) / denom : 0.0f;
            const float exactTau = static_cast<float>(bestTau) + std::clamp(shift, -0.5f, 0.5f);

            detectedPeriodSamples = exactTau;
            const float freq = static_cast<float>(fs) / exactTau;
            const float newMidi = 69.0f + 12.0f * std::log2(freq / 440.0f);

            if (!wasVoiced || std::abs(newMidi - centerPitchMidi) > 0.65f)
            {
                centerPitchMidi = newMidi;
                if (!wasVoiced)
                    smoothedPitchMidi = newMidi;
                noteHoldSamples = 0;
            }
            else
            {
                centerPitchMidi += 0.06f * (newMidi - centerPitchMidi);
            }

            detectedMidi = newMidi;
            voicedConfidence = 1.0f - minVal;

            if (p.autoKeyListening && voicedConfidence > 0.80f)
            {
                const int pc = ((static_cast<int>(std::round(newMidi)) % 12) + 12) % 12;
                pitchClassHist[static_cast<size_t>(pc)] += 1.0f;
                autoKeyTotalWeight += 1.0f;
            }
        }
        else
        {
            voicedConfidence *= 0.60f;
        }
    }

    void updateTargetNote(const Params& p)
    {
        if (voicedConfidence <= 0.70f) return;

        bool anyActive = false;
        for (bool b : p.activeNotes) if (b) { anyActive = true; break; }
        if (!anyActive) return;

        int bestNote = lastTargetNote;
        float bestDist = 100.0f;
        const int baseMidi = static_cast<int>(std::round(centerPitchMidi));

        for (int n = baseMidi - 6; n <= baseMidi + 6; ++n)
        {
            const int pc = ((n % 12) + 12) % 12;
            if (!p.activeNotes[static_cast<size_t>(pc)]) continue;

            float dist = std::abs(centerPitchMidi - static_cast<float>(n));
            const int lastPc = ((lastTargetNote % 12) + 12) % 12;
            if (n == lastTargetNote && p.activeNotes[static_cast<size_t>(lastPc)])
                dist -= 0.22f;

            if (dist < bestDist)
            {
                bestDist = dist;
                bestNote = n;
            }
        }

        if (bestNote != lastTargetNote)
        {
            lastTargetNote = bestNote;
            noteHoldSamples = 0;
        }
    }
};
