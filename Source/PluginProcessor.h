#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>

// LowForge - synth novo do zero (MLL). Part A/B, noise, FUNIL, master FX.
class LowForgeProcessor : public juce::AudioProcessor
{
public:
    LowForgeProcessor();
    ~LowForgeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "LowForge"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }
    int getNumPrograms() override { return 128; }
    int getCurrentProgram() override { return currentSlot; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& name) override;
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    float param (const juce::String& id) const
    {
        if (auto* p = apvts.getRawParameterValue (id)) return p->load();
        return 0.0f;
    }
    void setParam (const juce::String& id, float value);

    // Estado nao-parametro (preset/banco/FUNIL/idioma/midi learn)
    int currentBank = 0;
    int currentSlot = 0;
    juce::String presetName = "Init Preset";
    std::vector<int> funilChain;           // ids de elementos, repetiveis
    bool languageChosen = false;
    std::map<int, juce::String> midiLearnMap; // CC -> param id
    std::atomic<bool> midiLearnArmed { false };
    juce::String midiLearnTarget;
    std::atomic<float> meterA { 0.0f }, meterB { 0.0f };
    std::atomic<int> activeVoices { 0 };
    juce::MidiKeyboardState keyboardState;
    double hostBpm = 120.0;

    void savePresetToSlot();
    void loadPresetFromSlot();
    void initPreset();
    juce::File bankFile (int bank) const;
    juce::File settingsFile() const;
    void saveSettings();
    void loadSettings();

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    struct Env
    {
        float level = 0.0f; int stage = 0; // 0 idle 1 A 2 D 3 S 4 R
        void noteOn (bool retrig) { if (retrig || stage == 0) level = 0.0f; stage = 1; }
        void noteOff() { if (stage != 0) stage = 4; }
        // coeficientes pre-calculados por bloco (sem exp por sample)
        float next (float aCoef, float dCoef, float s, float rCoef)
        {
            switch (stage)
            {
                case 1: level += (1.0f - level) * aCoef; if (level > 0.999f) { level = 1.0f; stage = 2; } break;
                case 2: level += (s - level) * dCoef; if (std::abs (level - s) < 0.001f) stage = 3; break;
                case 3: level = s; break;
                case 4: level += (0.0f - level) * rCoef; if (level < 0.0005f) { level = 0.0f; stage = 0; } break;
                default: level = 0.0f; break;
            }
            return level;
        }
        bool idle() const { return stage == 0; }
    };

    struct SVF
    {
        float low = 0, band = 0;
        void reset() { low = band = 0; }
        // retorna {lo, band, hi, all}
        std::array<float, 4> next (float in, float cutoffHz, float reso, double sr)
        {
            float f = 2.0f * juce::MathConstants<float>::pi * juce::jlimit (20.0f, 18000.0f, cutoffHz) / (float) sr; // aprox. sem sin por sample
            f = juce::jlimit (0.001f, 0.95f, f);
            float q = 1.0f - reso * 0.92f;
            float high = in - low - q * band;
            band += f * high;
            low += f * band;
            float all = low + high - q * band;
            return { low, band, high, all };
        }
    };

    struct Voice
    {
        bool active = false, held = false;
        int note = 60; float velocity = 1.0f;
        double freq = 440.0, targetFreq = 440.0;
        double phase[4][8] {};
        double lfoPhase[2] {};
        Env ampEnv[2], modEnv[2], noiseEnv;
        SVF filter[2][2], noiseFilter[2];
        float pinkState[3] {}, brownState = 0;
        uint32_t rng = 22222;
        float noiseSample (int type)
        {
            rng = rng * 1664525u + 1013904223u;
            float white = ((float) (rng >> 9) / 8388608.0f) - 1.0f;
            if (type == 0) return white;
            if (type == 1)
            {
                pinkState[0] = 0.997f * pinkState[0] + 0.029591f * white;
                pinkState[1] = 0.985f * pinkState[1] + 0.032534f * white;
                pinkState[2] = 0.95f * pinkState[2] + 0.048056f * white;
                return (pinkState[0] + pinkState[1] + pinkState[2] + white * 0.05f) * 3.5f;
            }
            brownState = (brownState + 0.02f * white) / 1.02f;
            return brownState * 3.5f;
        }
    };

    std::array<Voice, 16> voices;
    std::vector<int> heldNotes;
    float pitchBend = 0.0f, modWheel = 0.0f, aftertouch = 0.0f;
    double sampleRate = 44100.0;
    int arpStep = 0; double arpCounter = 0.0; int arpNote = -1;

    // FX state
    struct Biquad { float b0=1,b1=0,b2=0,a1=0,a2=0,x1=0,x2=0,y1=0,y2=0;
        float next (float x) { float y = b0*x + b1*x1 + b2*x2 - a1*y1 - a2*y2; x2=x1; x1=x; y2=y1; y1=y; return y; }
        void peaking (double sr, float freq, float gainDb, float q)
        {
            float A = std::pow (10.0f, gainDb / 40.0f);
            float w = 2.0f * juce::MathConstants<float>::pi * freq / (float) sr;
            float alpha = std::sin (w) / (2.0f * q);
            float a0 = 1.0f + alpha / A;
            b0 = (1.0f + alpha * A) / a0; b1 = -2.0f * std::cos (w) / a0; b2 = (1.0f - alpha * A) / a0;
            a1 = b1; a2 = (1.0f - alpha / A) / a0;
        }
    };
    Biquad eqBands[4][2];
    float distLpState[2] {}, distHpState[2] {};
    std::vector<float> delayBuf[2]; int delayPos = 0; float delayPitchPhase = 0.0f;
    // reverb simples (combs + allpass)
    struct Comb { std::vector<float> buf; int pos = 0; float lp = 0;
        float next (float in, float fb, float damp) { float y = buf[(size_t) pos]; lp = y * (1.0f - damp) + lp * damp; buf[(size_t) pos] = in + lp * fb; pos = (pos + 1) % (int) buf.size(); return y; } };
    struct Allpass { std::vector<float> buf; int pos = 0;
        float next (float in, float g) { float y = buf[(size_t) pos]; float out = -g * in + y; buf[(size_t) pos] = in + g * out; pos = (pos + 1) % (int) buf.size(); return out; } };
    Comb combs[2][6]; Allpass allpasses[2][3];
    float chorusBuf[2][8192] {}; int chorusPos = 0; double chorusPhase = 0;
    float phaserState[2][4] {}; double phaserPhase = 0;
    float compEnv = 0.0f;
    float funilLp[16][2] {}; // estado simples por slot da cadeia
    int decimateHold[2] {}; float decimateVal[2] {};


    // Snapshot de parametros lido UMA vez por bloco. Antes, param("id") era
    // chamado >100x por sample por voz (String + busca no APVTS + alocacao),
    // o que estourava a CPU. Agora o DSP le so estes campos.
    struct BlockParams
    {
        int oscWave[4] {}, oscPitch[4] {}, oscNote[4] {}, oscVoices[4] {};
        float oscFine[4] {}, oscVolume[4] {}, oscPhase[4] {}, oscDetune[4] {}, oscStereo[4] {}, oscPan[4] {};
        bool oscRetrig[4] {}, oscSolo[4] {};
        double oscRatio[4] { 1,1,1,1 };          // exp2(semitons/12) por bloco
        double unisonRatio[4][8] {};             // spread do unison por bloco
        float ampS[2] {}, ampCoefA[2] {}, ampCoefD[2] {}, ampCoefR[2] {};
        int filterInput[2] {}, filterType[2] {}; bool filterSlope24[2] {};
        float filterCutoff[2] {}, filterReso[2] {};
        float fcCutoff=0, fcReso=0, fcKeytrack=0, fcDrive=0, fcDriveNorm=1;
        float modEnvS[2] {}, modEnvAmount[2] {}, modCoefA[2] {}, modCoefD[2] {}, modCoefR[2] {};
        int modEnvDest1[2] {}, modEnvDest2[2] {};
        int lfoWave[2] {}, lfoDest[2] {}; bool lfoFree[2] {};
        float lfoRate[2] {}, lfoGain[2] {}, lfoOffset[2] {};
        int miscRoute[2][3] {};
        float mixA=0, mixB=0, mixMain=0, mixPan=0;
        bool noiseOn=false, noiseSolo=false; int noiseType=0, noiseFilterType=0, noiseOutput=2;
        float noiseVolume=0, noisePan=0, noiseCutoff=8000, noiseReso=0, noiseS=0;
        float noiseCoefA=0, noiseCoefD=0, noiseCoefR=0;
        bool funilOn=false; int funilFmMode=0, funilFmSource=0, funilFmTarget=0; float funilFmAmount=0;
        bool fxArpegOn=false, fxDistortOn=false, fxPhaserOn=false, fxChorusOn=false, fxEqOn=false,
             fxDelayOn=false, fxDelayPingPong=false, fxReverbOn=false, fxComprOn=false;
        float fxArpegRate=0, fxArpegGate=0; int fxArpegMode=0;
        int fxDistortMode=0, fxDistortType=0;
        float fxDistortAmount=0, fxDistortDrive=0, fxDistortMix=0, fxDistortLo=300, fxDistortHi=3200;
        float fxPhaserRate=0, fxPhaserDepth=0, fxPhaserMix=0;
        float fxChorusRate=0, fxChorusDepth=0, fxChorusMix=0;
        int fxEqBands=0; float fxEqFreq[4] {}, fxEqGain[4] {}, fxEqQ[4] {};
        float fxDelayTime=0, fxDelayFeedback=0, fxDelayPitch=0, fxDelayMix=0, delayPitchRatio=1;
        int fxReverbType=0;
        float fxReverbSize=0, fxReverbDecay=0, fxReverbDamping=0, fxReverbMix=0;
        float fxComprThreshold=0, fxComprRatio=1, fxComprAttack=0, fxComprMix=0, comprThreshLin=1;
        bool cfgSync=false, cfgMonoLegato=false; int cfgBendRange=12, cfgLegatoMode=0, cfgPolyphony=16;
        float cfgPortamento=0;
    };
    BlockParams bp;
    void snapshotParams();
    float distCacheLo=-1, distCacheHi=-1, distALo=0, distAHi=0;

    void noteOn (int note, float velocity);
    void noteOff (int note);
    float oscSample (int wave, double phase, double inc);
    void processFx (juce::AudioBuffer<float>& buffer, int numSamples);
    void applyDistortion (float& l, float& r, float amount, float drive, float mix,
                          int type, int mode, float loHz, float hiHz);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowForgeProcessor)
};
