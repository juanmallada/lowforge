#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

static String oscId (int part, int osc, const String& name)
{ return "osc" + String (part) + String (osc) + name; }

AudioProcessorValueTreeState::ParameterLayout LowForgeProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto add = [&p] (std::unique_ptr<RangedAudioParameter> param) { p.push_back (std::move (param)); };
    auto flt = [&add] (const String& id, const String& name, float lo, float hi, float def)
    { add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi), def)); };
    auto fltSkew = [&add] (const String& id, const String& name, float lo, float hi, float def, float skew)
    { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (skew);
      add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def)); };
    auto choice = [&add] (const String& id, const String& name, StringArray opts, int def)
    { add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, opts, def)); };
    auto boolean = [&add] (const String& id, const String& name, bool def)
    { add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };
    auto integer = [&add] (const String& id, const String& name, int lo, int hi, int def)
    { add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def)); };

    const StringArray waves { "SAW", "SQUARE", "PULSE", "TRIANGLE", "SINE" };
    for (int part = 0; part < 2; ++part)
    {
        String pn = part == 0 ? "A" : "B";
        for (int osc = 0; osc < 2; ++osc)
        {
            String on = pn + String (osc + 1);
            choice (oscId (part, osc, "Wave"), "Osc " + on + " Wave", waves, 0);
            integer (oscId (part, osc, "Pitch"), "Osc " + on + " Pitch", -12, 12, 0);
            integer (oscId (part, osc, "Note"), "Osc " + on + " Note", -12, 12, 0);
            flt (oscId (part, osc, "Fine"), "Osc " + on + " Fine", -100.0f, 100.0f, 0.0f);
            flt (oscId (part, osc, "Volume"), "Osc " + on + " Volume", 0.0f, 1.0f, osc == 0 ? 0.8f : 0.0f);
            flt (oscId (part, osc, "Phase"), "Osc " + on + " Phase", 0.0f, 1.0f, 0.0f);
            flt (oscId (part, osc, "Detune"), "Osc " + on + " Detune", -100.0f, 100.0f, 0.0f);
            flt (oscId (part, osc, "Stereo"), "Osc " + on + " Stereo", 0.0f, 1.0f, 0.0f);
            flt (oscId (part, osc, "Pan"), "Osc " + on + " Pan", -1.0f, 1.0f, 0.0f);
            integer (oscId (part, osc, "Voices"), "Osc " + on + " Voices", 1, 8, 1);
            boolean (oscId (part, osc, "Retrig"), "Osc " + on + " Retrig", false);
            boolean (oscId (part, osc, "Solo"), "Osc " + on + " Solo", false);
        }
        fltSkew ("amp" + pn + "A", "Amp " + pn + " Attack", 0.001f, 4.0f, 0.003f, 0.2f);
        fltSkew ("amp" + pn + "D", "Amp " + pn + " Decay", 0.001f, 4.0f, 0.3f, 0.2f);
        flt ("amp" + pn + "S", "Amp " + pn + " Sustain", 0.0f, 1.0f, 0.8f);
        fltSkew ("amp" + pn + "R", "Amp " + pn + " Release", 0.001f, 4.0f, 0.25f, 0.2f);
        choice ("filter" + pn + "Input", "Filter " + pn + " Input", { "-", "A", "B", "AB" }, 0);
        choice ("filter" + pn + "Type", "Filter " + pn + " Type", { "LO", "BAND", "HI", "ALL" }, 0);
        choice ("filter" + pn + "Slope", "Filter " + pn + " Slope", { "12dB", "24dB" }, 1);
        fltSkew ("filter" + pn + "Cutoff", "Filter " + pn + " Cutoff", 20.0f, 18000.0f, 12000.0f, 1000.0f);
        flt ("filter" + pn + "Reso", "Filter " + pn + " Reso", 0.0f, 1.0f, 0.1f);
    }
    // Filter Control (global)
    flt ("fcCutoff", "Filter Control Cutoff", -1.0f, 1.0f, 0.0f);
    flt ("fcReso", "Filter Control Reso", -1.0f, 1.0f, 0.0f);
    flt ("fcKeytrack", "Filter Control Keytrack", 0.0f, 1.0f, 0.0f);
    flt ("fcDrive", "Filter Control Drive", 0.0f, 1.0f, 0.0f);

    const StringArray dests { "-", "Cutoff AB", "Reso AB", "Phase A", "Phase B",
                              "LFO1 Gain", "LFO2 Gain", "Pan", "Pitch" };
    for (int i = 0; i < 2; ++i)
    {
        String n = String (i + 1);
        fltSkew ("modEnv" + n + "A", "Mod Env " + n + " Attack", 0.001f, 4.0f, 0.003f, 0.2f);
        fltSkew ("modEnv" + n + "D", "Mod Env " + n + " Decay", 0.001f, 4.0f, 0.3f, 0.2f);
        flt ("modEnv" + n + "S", "Mod Env " + n + " Sustain", 0.0f, 1.0f, 0.0f);
        fltSkew ("modEnv" + n + "R", "Mod Env " + n + " Release", 0.001f, 4.0f, 0.25f, 0.2f);
        choice ("modEnv" + n + "Dest1", "Mod Env " + n + " Dest 1", dests, i == 0 ? 1 : 1);
        choice ("modEnv" + n + "Dest2", "Mod Env " + n + " Dest 2", dests, i == 0 ? 0 : 2);
        flt ("modEnv" + n + "Amount", "Mod Env " + n + " Amount", -1.0f, 1.0f, 0.5f);
        choice ("lfo" + n + "Wave", "LFO " + n + " Wave", { "Sine", "Triangle", "Square", "Saw" }, 0);
        boolean ("lfo" + n + "Free", "LFO " + n + " Free", false);
        fltSkew ("lfo" + n + "Rate", "LFO " + n + " Rate", 0.01f, 30.0f, 1.0f, 1.0f);
        flt ("lfo" + n + "Gain", "LFO " + n + " Gain", 0.0f, 1.0f, 0.0f);
        flt ("lfo" + n + "Offset", "LFO " + n + " Offset", -1.0f, 1.0f, 0.0f);
        choice ("lfo" + n + "Dest", "LFO " + n + " Dest", dests, i == 0 ? 1 : 3);
    }
    const StringArray miscRoutes { "-", "Velocity -> Cutoff AB", "ModWheel -> LFO1 Gain",
        "Amp Env A -> LFO1 Gain", "Velocity -> Reso AB", "ModWheel -> Cutoff AB",
        "Aftertouch -> Cutoff AB", "Velocity -> Pan", "ModWheel -> Pitch" };
    for (int m = 0; m < 2; ++m)
        for (int s = 0; s < 3; ++s)
        {
            int def = (m == 0 && s == 0) ? 1 : (m == 0 && s == 1) ? 2 : (m == 1 && s == 0) ? 3 : 0;
            choice ("misc" + String (m + 1) + "Src" + String (s + 1),
                    "Misc " + String (m + 1) + " Source " + String (s + 1), miscRoutes, def);
        }

    // Mixer
    flt ("mixA", "Mix A", 0.0f, 1.0f, 0.8f);
    flt ("mixB", "Mix B", 0.0f, 1.0f, 0.0f);
    flt ("mixMain", "Main", 0.0f, 1.0f, 0.8f);
    flt ("mixPan", "Master Pan", -1.0f, 1.0f, 0.0f);

    // Noise
    boolean ("noiseOn", "Noise On", false);
    boolean ("noiseSolo", "Noise Solo", false);
    choice ("noiseType", "Noise Type", { "White", "Pink", "Brown" }, 0);
    flt ("noiseVolume", "Noise Volume", 0.0f, 1.0f, 0.5f);
    flt ("noisePan", "Noise Pan", -1.0f, 1.0f, 0.0f);
    choice ("noiseFilterType", "Noise Filter", { "Lowpass", "Highpass", "Bandpass" }, 0);
    fltSkew ("noiseCutoff", "Noise Cutoff", 20.0f, 18000.0f, 8000.0f, 1000.0f);
    flt ("noiseReso", "Noise Reso", 0.0f, 1.0f, 0.1f);
    choice ("noiseOutput", "Noise Output", { "Filter A", "Filter B", "Direct", "FX" }, 2);
    fltSkew ("noiseA", "Noise Attack", 0.001f, 4.0f, 0.003f, 0.2f);
    fltSkew ("noiseD", "Noise Decay", 0.001f, 4.0f, 0.3f, 0.2f);
    flt ("noiseS", "Noise Sustain", 0.0f, 1.0f, 0.8f);
    fltSkew ("noiseR", "Noise Release", 0.001f, 4.0f, 0.25f, 0.2f);

    // FUNIL
    boolean ("funilOn", "FUNIL On", false);
    choice ("funilFmMode", "FUNIL Mod Mode", { "FM", "AM", "Ring", "Sync" }, 0);
    choice ("funilFmSource", "FUNIL Mod Source", { "OSC A1", "OSC A2", "OSC B1", "OSC B2" }, 3);
    choice ("funilFmTarget", "FUNIL Mod Target", { "OSC A1", "OSC A2", "OSC B1", "OSC B2" }, 0);
    flt ("funilFmAmount", "FUNIL Mod Amount", 0.0f, 1.0f, 0.0f);

    // Master FX - nada ativo ate ativar
    boolean ("fxArpegOn", "Arpeg On", false);
    flt ("fxArpegRate", "Arpeg Rate", 0.0f, 1.0f, 0.5f);
    flt ("fxArpegGate", "Arpeg Gate", 0.1f, 1.0f, 0.8f);
    choice ("fxArpegMode", "Arpeg Mode", { "Up", "Down", "UpDown", "Random" }, 0);
    boolean ("fxDistortOn", "Distort On", false);
    choice ("fxDistortMode", "Distort Mode", { "TOTAL", "BAND" }, 0);
    choice ("fxDistortType", "Distort Type", { "Overdrive", "Hard Clip", "Foldback", "Decimate", "Tube" }, 0);
    flt ("fxDistortAmount", "Distort Amount", 0.0f, 1.0f, 0.5f);
    flt ("fxDistortDrive", "Distort Drive", 0.0f, 1.0f, 0.5f);
    flt ("fxDistortMix", "Distort Mix", 0.0f, 1.0f, 1.0f);
    fltSkew ("fxDistortLo", "Distort Band Low", 20.0f, 8000.0f, 300.0f, 500.0f);
    fltSkew ("fxDistortHi", "Distort Band High", 100.0f, 16000.0f, 3200.0f, 2000.0f);
    boolean ("fxPhaserOn", "Phaser On", false);
    flt ("fxPhaserRate", "Phaser Rate", 0.0f, 1.0f, 0.3f);
    flt ("fxPhaserDepth", "Phaser Depth", 0.0f, 1.0f, 0.5f);
    flt ("fxPhaserMix", "Phaser Mix", 0.0f, 1.0f, 0.5f);
    boolean ("fxChorusOn", "Chorus On", false);
    flt ("fxChorusRate", "Chorus Rate", 0.0f, 1.0f, 0.3f);
    flt ("fxChorusDepth", "Chorus Depth", 0.0f, 1.0f, 0.5f);
    flt ("fxChorusMix", "Chorus Mix", 0.0f, 1.0f, 0.5f);
    boolean ("fxEqOn", "EQ On", false);
    integer ("fxEqBands", "EQ Bands", 0, 4, 0);
    for (int b = 0; b < 4; ++b)
    {
        String bn = String (b + 1);
        fltSkew ("fxEqFreq" + bn, "EQ Band " + bn + " Freq", 20.0f, 18000.0f, 100.0f * (float) (1 << (b * 2)), 1000.0f);
        flt ("fxEqGain" + bn, "EQ Band " + bn + " Gain", -18.0f, 18.0f, 0.0f);
        flt ("fxEqQ" + bn, "EQ Band " + bn + " Q", 0.3f, 8.0f, 1.0f);
    }
    boolean ("fxDelayOn", "Delay On", false);
    flt ("fxDelayTime", "Delay Time", 0.01f, 2.0f, 0.375f);
    flt ("fxDelayFeedback", "Delay Feedback", 0.0f, 0.95f, 0.4f);
    flt ("fxDelayPitch", "Delay Pitch", -24.0f, 24.0f, 0.0f);
    flt ("fxDelayMix", "Delay Mix", 0.0f, 1.0f, 0.3f);
    boolean ("fxDelayPingPong", "Delay Ping-Pong", false);
    boolean ("fxReverbOn", "Reverb On", false);
    choice ("fxReverbType", "Reverb Type", { "-", "Hall", "Room", "Plate", "Spring", "Cathedral", "Shimmer" }, 0);
    flt ("fxReverbSize", "Reverb Size", 0.0f, 1.0f, 0.6f);
    flt ("fxReverbDecay", "Reverb Decay", 0.0f, 1.0f, 0.6f);
    flt ("fxReverbDamping", "Reverb Damping", 0.0f, 1.0f, 0.4f);
    flt ("fxReverbPreDelay", "Reverb PreDelay", 0.0f, 0.25f, 0.0f);
    flt ("fxReverbMix", "Reverb Mix", 0.0f, 1.0f, 0.3f);
    boolean ("fxComprOn", "Compressor On", false);
    flt ("fxComprThreshold", "Compressor Threshold", -48.0f, 0.0f, -18.0f);
    flt ("fxComprRatio", "Compressor Ratio", 1.0f, 20.0f, 4.0f);
    flt ("fxComprAttack", "Compressor Attack", 0.0f, 1.0f, 0.3f);
    flt ("fxComprMix", "Compressor Mix", 0.0f, 1.0f, 1.0f);

    // Config
    choice ("cfgLanguage", "Language", { "English", "Portuguese", "Spanish" }, 0);
    boolean ("cfgSync", "Sync", false);
    integer ("cfgBendRange", "Bend Range", 1, 36, 12);
    boolean ("cfgMonoLegato", "Mono Legato", false);
    choice ("cfgLegatoMode", "Legato Mode", { "Normal", "Slide" }, 0);
    flt ("cfgPortamento", "Portamento Time", 0.0f, 1.0f, 0.05f);
    choice ("cfgOversampling", "Oversampling", { "Off", "2x", "4x" }, 0);
    choice ("cfgUiSize", "UI Size", { "100%", "125%", "150%", "200%" }, 0);
    integer ("cfgPolyphony", "Polyphony", 1, 16, 16);

    return { p.begin(), p.end() };
}

LowForgeProcessor::LowForgeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LowForgeState", createLayout())
{
    funilChain = { 0, 1, 2, 3, 2 }; // OSC > Filter > Distortion > EQ > Delay > EQ (sem o OSC/MASTER fixos)
    loadSettings();
}

void LowForgeProcessor::setParam (const String& id, float value)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

bool LowForgeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == AudioChannelSet::mono();
}

void LowForgeProcessor::prepareToPlay (double sr, int)
{
    sampleRate = sr;
    delayBuf[0].assign ((size_t) (sr * 4.0), 0.0f);
    delayBuf[1].assign ((size_t) (sr * 4.0), 0.0f);
    delayPos = 0;
    const int combSizes[6] = { 1557, 1617, 1491, 1422, 1277, 1356 };
    const int apSizes[3] = { 225, 341, 441 };
    for (int ch = 0; ch < 2; ++ch)
    {
        for (int i = 0; i < 6; ++i)
        {
            combs[ch][i].buf.assign ((size_t) (combSizes[i] * sr / 44100.0) + (ch * 23), 0.0f);
            combs[ch][i].pos = 0; combs[ch][i].lp = 0;
        }
        for (int i = 0; i < 3; ++i)
        {
            allpasses[ch][i].buf.assign ((size_t) (apSizes[i] * sr / 44100.0) + (ch * 17), 0.0f);
            allpasses[ch][i].pos = 0;
        }
    }
    for (auto& v : voices) { v.active = false; v.ampEnv[0].stage = v.ampEnv[1].stage = 0; }
}

static float polyBlep (double t, double dt)
{
    if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
    return 0.0f;
}

float LowForgeProcessor::oscSample (int wave, double phase, double inc)
{
    double t = phase - std::floor (phase);
    switch (wave)
    {
        case 0: return (float) (2.0 * t - 1.0) - polyBlep (t, inc);                    // SAW
        case 1: { float v = t < 0.5 ? 1.0f : -1.0f;                                     // SQUARE
                  return v + polyBlep (t, inc) - polyBlep (std::fmod (t + 0.5, 1.0), inc); }
        case 2: { double pw = 0.25; float v = t < pw ? 1.0f : -1.0f;                   // PULSE
                  return v + polyBlep (t, inc) - polyBlep (std::fmod (t + 1.0 - pw, 1.0), inc); }
        case 3: return (float) (t < 0.5 ? 4.0 * t - 1.0 : 3.0 - 4.0 * t);              // TRIANGLE
        default: return (float) std::sin (t * MathConstants<double>::twoPi);            // SINE
    }
}


static float envCoef (float t, double sr)
{ return 1.0f - std::exp (-1.0f / juce::jmax (1.0f, t * (float) sr)); }

void LowForgeProcessor::snapshotParams()
{
    for (int part = 0; part < 2; ++part)
    {
        String pn = part == 0 ? "A" : "B";
        for (int osc = 0; osc < 2; ++osc)
        {
            int o = part * 2 + osc;
            bp.oscWave[o]    = (int) param (oscId (part, osc, "Wave"));
            bp.oscPitch[o]   = (int) param (oscId (part, osc, "Pitch"));
            bp.oscNote[o]    = (int) param (oscId (part, osc, "Note"));
            bp.oscFine[o]    = param (oscId (part, osc, "Fine"));
            bp.oscVolume[o]  = param (oscId (part, osc, "Volume"));
            bp.oscPhase[o]   = param (oscId (part, osc, "Phase"));
            bp.oscDetune[o]  = param (oscId (part, osc, "Detune"));
            bp.oscStereo[o]  = param (oscId (part, osc, "Stereo"));
            bp.oscPan[o]     = param (oscId (part, osc, "Pan"));
            bp.oscVoices[o]  = juce::jlimit (1, 8, (int) param (oscId (part, osc, "Voices")));
            bp.oscRetrig[o]  = param (oscId (part, osc, "Retrig")) > 0.5f;
            bp.oscSolo[o]    = param (oscId (part, osc, "Solo")) > 0.5f;
            double semis = bp.oscPitch[o] + bp.oscNote[o] + bp.oscFine[o] / 100.0 + bp.oscDetune[o] / 100.0;
            bp.oscRatio[o] = std::exp2 (semis / 12.0);
            for (int u = 0; u < 8; ++u)
            {
                double spread = bp.oscVoices[o] > 1 ? (u / (double) (bp.oscVoices[o] - 1) - 0.5) : 0.0;
                bp.unisonRatio[o][u] = std::exp2 (spread * bp.oscStereo[o] * 0.5 / 12.0 * 2.0);
            }
        }
        bp.ampS[part] = param ("amp" + pn + "S");
        bp.ampCoefA[part] = envCoef (param ("amp" + pn + "A"), sampleRate);
        bp.ampCoefD[part] = envCoef (param ("amp" + pn + "D"), sampleRate);
        bp.ampCoefR[part] = envCoef (param ("amp" + pn + "R"), sampleRate);
        bp.filterInput[part] = (int) param ("filter" + pn + "Input");
        bp.filterType[part] = (int) param ("filter" + pn + "Type");
        bp.filterSlope24[part] = param ("filter" + pn + "Slope") > 0.5f;
        bp.filterCutoff[part] = param ("filter" + pn + "Cutoff");
        bp.filterReso[part] = param ("filter" + pn + "Reso");
    }
    bp.fcCutoff = param ("fcCutoff"); bp.fcReso = param ("fcReso");
    bp.fcKeytrack = param ("fcKeytrack"); bp.fcDrive = param ("fcDrive");
    bp.fcDriveNorm = bp.fcDrive > 0.001f ? 0.7f / std::tanh ((1.0f + bp.fcDrive * 8.0f) * 0.5f) : 1.0f;
    for (int i = 0; i < 2; ++i)
    {
        String n = String (i + 1);
        bp.modEnvS[i] = param ("modEnv" + n + "S");
        bp.modEnvAmount[i] = param ("modEnv" + n + "Amount");
        bp.modCoefA[i] = envCoef (param ("modEnv" + n + "A"), sampleRate);
        bp.modCoefD[i] = envCoef (param ("modEnv" + n + "D"), sampleRate);
        bp.modCoefR[i] = envCoef (param ("modEnv" + n + "R"), sampleRate);
        bp.modEnvDest1[i] = (int) param ("modEnv" + n + "Dest1");
        bp.modEnvDest2[i] = (int) param ("modEnv" + n + "Dest2");
        bp.lfoWave[i] = (int) param ("lfo" + n + "Wave");
        bp.lfoFree[i] = param ("lfo" + n + "Free") > 0.5f;
        bp.lfoRate[i] = param ("lfo" + n + "Rate");
        bp.lfoGain[i] = param ("lfo" + n + "Gain");
        bp.lfoOffset[i] = param ("lfo" + n + "Offset");
        bp.lfoDest[i] = (int) param ("lfo" + n + "Dest");
        for (int s = 0; s < 3; ++s)
            bp.miscRoute[i][s] = (int) param ("misc" + n + "Src" + String (s + 1));
    }
    bp.mixA = param ("mixA"); bp.mixB = param ("mixB");
    bp.mixMain = param ("mixMain"); bp.mixPan = param ("mixPan");
    bp.noiseOn = param ("noiseOn") > 0.5f; bp.noiseSolo = param ("noiseSolo") > 0.5f;
    bp.noiseType = (int) param ("noiseType"); bp.noiseVolume = param ("noiseVolume");
    bp.noisePan = param ("noisePan"); bp.noiseFilterType = (int) param ("noiseFilterType");
    bp.noiseCutoff = param ("noiseCutoff"); bp.noiseReso = param ("noiseReso");
    bp.noiseOutput = (int) param ("noiseOutput"); bp.noiseS = param ("noiseS");
    bp.noiseCoefA = envCoef (param ("noiseA"), sampleRate);
    bp.noiseCoefD = envCoef (param ("noiseD"), sampleRate);
    bp.noiseCoefR = envCoef (param ("noiseR"), sampleRate);
    bp.funilOn = param ("funilOn") > 0.5f;
    bp.funilFmMode = (int) param ("funilFmMode");
    bp.funilFmSource = (int) param ("funilFmSource");
    bp.funilFmTarget = (int) param ("funilFmTarget");
    bp.funilFmAmount = param ("funilFmAmount");
    bp.fxArpegOn = param ("fxArpegOn") > 0.5f; bp.fxArpegRate = param ("fxArpegRate");
    bp.fxArpegGate = param ("fxArpegGate"); bp.fxArpegMode = (int) param ("fxArpegMode");
    bp.fxDistortOn = param ("fxDistortOn") > 0.5f;
    bp.fxDistortMode = (int) param ("fxDistortMode"); bp.fxDistortType = (int) param ("fxDistortType");
    bp.fxDistortAmount = param ("fxDistortAmount"); bp.fxDistortDrive = param ("fxDistortDrive");
    bp.fxDistortMix = param ("fxDistortMix"); bp.fxDistortLo = param ("fxDistortLo"); bp.fxDistortHi = param ("fxDistortHi");
    bp.fxPhaserOn = param ("fxPhaserOn") > 0.5f; bp.fxPhaserRate = param ("fxPhaserRate");
    bp.fxPhaserDepth = param ("fxPhaserDepth"); bp.fxPhaserMix = param ("fxPhaserMix");
    bp.fxChorusOn = param ("fxChorusOn") > 0.5f; bp.fxChorusRate = param ("fxChorusRate");
    bp.fxChorusDepth = param ("fxChorusDepth"); bp.fxChorusMix = param ("fxChorusMix");
    bp.fxEqOn = param ("fxEqOn") > 0.5f; bp.fxEqBands = (int) param ("fxEqBands");
    for (int b = 0; b < 4; ++b)
    {
        String bn = String (b + 1);
        bp.fxEqFreq[b] = param ("fxEqFreq" + bn);
        bp.fxEqGain[b] = param ("fxEqGain" + bn);
        bp.fxEqQ[b] = param ("fxEqQ" + bn);
    }
    bp.fxDelayOn = param ("fxDelayOn") > 0.5f; bp.fxDelayTime = param ("fxDelayTime");
    bp.fxDelayFeedback = param ("fxDelayFeedback"); bp.fxDelayPitch = param ("fxDelayPitch");
    bp.fxDelayMix = param ("fxDelayMix"); bp.fxDelayPingPong = param ("fxDelayPingPong") > 0.5f;
    bp.delayPitchRatio = std::exp2 (bp.fxDelayPitch / 12.0f);
    bp.fxReverbOn = param ("fxReverbOn") > 0.5f; bp.fxReverbType = (int) param ("fxReverbType");
    bp.fxReverbSize = param ("fxReverbSize"); bp.fxReverbDecay = param ("fxReverbDecay");
    bp.fxReverbDamping = param ("fxReverbDamping"); bp.fxReverbMix = param ("fxReverbMix");
    bp.fxComprOn = param ("fxComprOn") > 0.5f; bp.fxComprThreshold = param ("fxComprThreshold");
    bp.fxComprRatio = param ("fxComprRatio"); bp.fxComprAttack = param ("fxComprAttack");
    bp.fxComprMix = param ("fxComprMix");
    bp.comprThreshLin = std::pow (10.0f, bp.fxComprThreshold / 20.0f);
    bp.cfgSync = param ("cfgSync") > 0.5f; bp.cfgBendRange = (int) param ("cfgBendRange");
    bp.cfgMonoLegato = param ("cfgMonoLegato") > 0.5f; bp.cfgLegatoMode = (int) param ("cfgLegatoMode");
    bp.cfgPortamento = param ("cfgPortamento"); bp.cfgPolyphony = (int) param ("cfgPolyphony");
}

void LowForgeProcessor::noteOn (int note, float velocity)
{
    bool mono = bp.cfgMonoLegato;
    Voice* v = nullptr;
    if (mono)
    {
        for (auto& c : voices) if (c.active) { v = &c; break; }
    }
    if (v == nullptr)
    {
        int maxVoices = bp.cfgPolyphony;
        int count = 0;
        for (auto& c : voices) if (c.active) ++count;
        if (count < maxVoices)
            for (auto& c : voices) if (! c.active) { v = &c; break; }
        if (v == nullptr) // rouba a mais antiga
            v = &voices[0];
    }
    bool legato = mono && v->active && v->held;
    v->active = true; v->held = true; v->note = note; v->velocity = velocity;
    v->targetFreq = MidiMessage::getMidiNoteInHertz (note);
    if (! legato || bp.cfgLegatoMode == 0)
    {
        if (! legato) v->freq = v->targetFreq;
        for (int part = 0; part < 2; ++part)
        {
            v->ampEnv[part].noteOn (true);
            v->filter[part][0].reset(); v->filter[part][1].reset();
        }
        for (int i = 0; i < 2; ++i) v->modEnv[i].noteOn (true);
        v->noiseEnv.noteOn (true);
        for (int o = 0; o < 4; ++o)
        {
            bool retrig = bp.oscRetrig[o];
            if (retrig || ! legato)
                for (int u = 0; u < 8; ++u)
                    v->phase[o][u] = bp.oscPhase[o];
        }
        for (int i = 0; i < 2; ++i)
            if (! bp.lfoFree[i]) v->lfoPhase[i] = 0.0;
    }
}

void LowForgeProcessor::noteOff (int note)
{
    for (auto& v : voices)
        if (v.active && v.held && v.note == note)
        {
            v.held = false;
            for (int part = 0; part < 2; ++part) v.ampEnv[part].noteOff();
            for (int i = 0; i < 2; ++i) v.modEnv[i].noteOff();
            v.noiseEnv.noteOff();
        }
}

void LowForgeProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    snapshotParams();
    auto numSamples = buffer.getNumSamples();
    buffer.clear();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm()) hostBpm = *bpm;

    keyboardState.processNextMidiBuffer (midi, 0, numSamples, true);
    // MIDI
    for (auto meta : midi)
    {
        auto msg = meta.getMessage();
        if (msg.isNoteOn())
        {
            heldNotes.push_back (msg.getNoteNumber());
            if (! bp.fxArpegOn)
                noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
        }
        else if (msg.isNoteOff())
        {
            heldNotes.erase (std::remove (heldNotes.begin(), heldNotes.end(), msg.getNoteNumber()), heldNotes.end());
            if (! bp.fxArpegOn) noteOff (msg.getNoteNumber());
        }
        else if (msg.isPitchWheel())
            pitchBend = (msg.getPitchWheelValue() - 8192) / 8192.0f;
        else if (msg.isController())
        {
            int cc = msg.getControllerNumber();
            if (cc == 1) modWheel = msg.getControllerValue() / 127.0f;
            if (midiLearnArmed.load() && midiLearnTarget.isNotEmpty())
            {
                midiLearnMap[cc] = midiLearnTarget;
                midiLearnArmed = false;
                saveSettings();
            }
            else if (auto it = midiLearnMap.find (cc); it != midiLearnMap.end())
            {
                if (auto* p = apvts.getParameter (it->second))
                    p->setValueNotifyingHost (msg.getControllerValue() / 127.0f);
            }
        }
        else if (msg.isChannelPressure())
            aftertouch = msg.getChannelPressureValue() / 127.0f;
    }
    midi.clear();

    // Arpeggiator simples
    if (bp.fxArpegOn)
    {
        double rate = bp.cfgSync ? hostBpm / 60.0 * 2.0
                                               : 1.0 + bp.fxArpegRate * 15.0;
        arpCounter += numSamples / sampleRate * rate;
        if (arpCounter >= 1.0)
        {
            arpCounter -= 1.0;
            if (arpNote >= 0) noteOff (arpNote);
            if (! heldNotes.empty())
            {
                auto sorted = heldNotes;
                std::sort (sorted.begin(), sorted.end());
                int mode = bp.fxArpegMode;
                int idx = 0;
                if (mode == 0) idx = arpStep % (int) sorted.size();
                else if (mode == 1) idx = (int) sorted.size() - 1 - (arpStep % (int) sorted.size());
                else if (mode == 2) { int n = (int) sorted.size(); int cyc = juce::jmax (1, 2 * n - 2); int s = arpStep % cyc; idx = s < n ? s : cyc - s; }
                else idx = Random::getSystemRandom().nextInt ((int) sorted.size());
                arpNote = sorted[(size_t) idx];
                noteOn (arpNote, 0.9f);
                ++arpStep;
            }
            else arpNote = -1;
        }
    }
    else if (arpNote >= 0) { noteOff (arpNote); arpNote = -1; }

    float* outL = buffer.getWritePointer (0);
    float* outR = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : outL;

    // Solo: se algum solo ligado, so ele(s) soa(m)
    bool anySolo = bp.noiseSolo;
    for (int o = 0; o < 4; ++o) anySolo = anySolo || bp.oscSolo[o];

    double bendFactor = std::exp2 ((pitchBend * bp.cfgBendRange) / 12.0); // miscPitch entra abaixo
    float porta = bp.cfgPortamento;
    float portaCoef = porta <= 0.001f ? 1.0f : 1.0f - std::exp (-1.0f / (porta * (float) sampleRate));

    // Misc routes -> modulacoes globais
    float miscCutoff = 0, miscReso = 0, miscLfo1Gain = 0, miscPan = 0, miscPitch = 0;
    for (int m = 0; m < 2; ++m)
        for (int s = 0; s < 3; ++s)
        {
            int route = bp.miscRoute[m][s];
            switch (route)
            {
                case 2: miscLfo1Gain += modWheel; break;
                case 5: miscCutoff += modWheel; break;
                case 6: miscCutoff += aftertouch; break;
                case 8: miscPitch += modWheel * 2.0f; break;
                default: break;
            }
        }

    if (miscPitch != 0.0f) bendFactor *= std::exp2 (miscPitch / 12.0);
    float peakA = 0, peakB = 0;
    int voicesNow = 0;

    for (auto& v : voices)
    {
        if (! v.active) continue;
        ++voicesNow;
        for (int i = 0; i < numSamples; ++i)
        {
            v.freq += (v.targetFreq - v.freq) * portaCoef;
            double baseFreq = v.freq * bendFactor;

            // Mod envs e LFOs
            float modEnvVal[2], lfoVal[2];
            for (int e = 0; e < 2; ++e)
            {
                modEnvVal[e] = v.modEnv[e].next (bp.modCoefA[e], bp.modCoefD[e], bp.modEnvS[e], bp.modCoefR[e])
                               * bp.modEnvAmount[e];
                float gain = bp.lfoGain[e] + (e == 0 ? miscLfo1Gain : 0.0f);
                if (gain > 0.001f)
                {
                    float rate = bp.lfoRate[e];
                    if (bp.cfgSync) rate = (float) (hostBpm / 60.0) * rate / 4.0f;
                    v.lfoPhase[e] += rate / sampleRate;
                    double lp = v.lfoPhase[e] - std::floor (v.lfoPhase[e]);
                    int lw = bp.lfoWave[e];
                    float lfoRaw = lw == 0 ? (float) std::sin (lp * MathConstants<double>::twoPi)
                                 : lw == 1 ? (float) (lp < 0.5 ? 4 * lp - 1 : 3 - 4 * lp)
                                 : lw == 2 ? (lp < 0.5 ? 1.0f : -1.0f)
                                           : (float) (2 * lp - 1);
                    lfoVal[e] = lfoRaw * juce::jlimit (0.0f, 1.0f, gain);
                }
                else lfoVal[e] = 0.0f;
            }
            // Misc por voz (velocity/amp env)
            float vMiscCutoff = miscCutoff, vMiscReso = miscReso, vMiscPan = miscPan;
            for (int m = 0; m < 2; ++m)
                for (int s = 0; s < 3; ++s)
                {
                    int route = bp.miscRoute[m][s];
                    if (route == 1) vMiscCutoff += v.velocity - 0.5f;
                    else if (route == 4) vMiscReso += v.velocity - 0.5f;
                    else if (route == 7) vMiscPan += v.velocity - 0.5f;
                    else if (route == 3) lfoVal[0] *= (0.5f + v.ampEnv[0].level);
                }

            // Destinos
            float destCutoff = vMiscCutoff, destReso = vMiscReso, destPhaseA = 0, destPhaseB = 0, destPan = vMiscPan, destPitch = 0;
            auto applyDest = [&] (int dest, float val)
            {
                switch (dest)
                {
                    case 1: destCutoff += val; break;
                    case 2: destReso += val; break;
                    case 3: destPhaseA += val; break;
                    case 4: destPhaseB += val; break;
                    case 5: lfoVal[0] *= (1.0f + val); break;
                    case 6: lfoVal[1] *= (1.0f + val); break;
                    case 7: destPan += val; break;
                    case 8: destPitch += val * 12.0f; break;
                    default: break;
                }
            };
            for (int e = 0; e < 2; ++e)
            {
                applyDest (bp.modEnvDest1[e], modEnvVal[e]);
                applyDest (bp.modEnvDest2[e], modEnvVal[e]);
                applyDest (bp.lfoDest[e], lfoVal[e]);
            }
            if (destPitch != 0.0f) baseFreq *= std::exp2 (destPitch / 12.0);

            // Osciladores
            float oscOut[4][2] = {};
            float rawOsc[4] = {};
            int fmMode = (int) bp.funilFmMode;
            int fmSrc = (int) bp.funilFmSource;
            int fmTgt = (int) bp.funilFmTarget;
            float fmAmt = bp.funilFmAmount;
            bool funilMod = bp.funilOn && fmAmt > 0.001f;

            for (int o = 0; o < 4; ++o)
            {
                int part = o / 2;
                float vol = bp.oscVolume[o];
                if (anySolo && ! bp.oscSolo[o]) vol = 0.0f;
                if ((part == 0 ? bp.mixA : bp.mixB) <= 0.001f && ! (funilMod && o == fmSrc)) vol = 0.0f;
                if (vol <= 0.001f && ! (funilMod && o == fmSrc)) continue; // osc mudo nao processa
                int wave = bp.oscWave[o];
                double freq = baseFreq * bp.oscRatio[o];
                if (funilMod && o == fmTgt && fmMode == 0)
                    freq *= std::exp2 (rawOsc[fmSrc] * fmAmt * 2.0);
                int unison = bp.oscVoices[o];
                float stereo = bp.oscStereo[o];
                float pan = juce::jlimit (-1.0f, 1.0f, bp.oscPan[o] + destPan);
                float phaseMod = part == 0 ? destPhaseA : destPhaseB;
                float sumL = 0, sumR = 0;
                for (int u = 0; u < unison; ++u)
                {
                    double spread = unison > 1 ? (u / (double) (unison - 1) - 0.5) : 0.0;
                    double f = freq * bp.unisonRatio[o][u];
                    double inc = f / sampleRate;
                    double prevPhase = v.phase[o][u];
                    v.phase[o][u] += inc;
                    if (funilMod && o == fmTgt && fmMode == 3 && u == 0)
                    {
                        // Sync: fonte cruzou o ciclo -> reseta alvo
                        if (rawOsc[fmSrc] > 0.9f) v.phase[o][u] = bp.oscPhase[o];
                    }
                    float s = oscSample (wave, v.phase[o][u] + phaseMod * 0.5, inc);
                    if (u == 0) rawOsc[o] = s;
                    float upan = juce::jlimit (-1.0f, 1.0f, pan + (float) spread * stereo);
                    sumL += s * std::sqrt (0.5f * (1.0f - upan));
                    sumR += s * std::sqrt (0.5f * (1.0f + upan));
                    (void) prevPhase;
                }
                float norm = 1.0f / std::sqrt ((float) unison);
                oscOut[o][0] = sumL * norm * vol;
                oscOut[o][1] = sumR * norm * vol;
                if (funilMod && o == fmTgt && (fmMode == 1 || fmMode == 2))
                {
                    float m = fmMode == 1 ? (0.5f + 0.5f * rawOsc[fmSrc] * fmAmt + (1.0f - fmAmt) * 0.5f)
                                          : (1.0f - fmAmt + fmAmt * rawOsc[fmSrc]);
                    oscOut[o][0] *= m; oscOut[o][1] *= m;
                }
            }

            // Noise
            float noiseL = 0, noiseR = 0;
            int noiseOutSel = (int) bp.noiseOutput;
            if (bp.noiseOn && (! anySolo || bp.noiseSolo))
            {
                float nEnv = v.noiseEnv.next (bp.noiseCoefA, bp.noiseCoefD, bp.noiseS, bp.noiseCoefR);
                float n = v.noiseSample ((int) bp.noiseType) * bp.noiseVolume * nEnv;
                int nft = (int) bp.noiseFilterType; // 0 LP 1 HP 2 BP
                int svfIdx = nft == 0 ? 0 : nft == 1 ? 2 : 1;
                float nl = v.noiseFilter[0].next (n, bp.noiseCutoff, bp.noiseReso, sampleRate)[(size_t) svfIdx];
                float nr = v.noiseFilter[1].next (n, bp.noiseCutoff, bp.noiseReso, sampleRate)[(size_t) svfIdx];
                float npan = bp.noisePan;
                noiseL = nl * std::sqrt (0.5f * (1.0f - npan));
                noiseR = nr * std::sqrt (0.5f * (1.0f + npan));
            }
            else
                v.noiseEnv.next (bp.noiseCoefA, bp.noiseCoefD, bp.noiseS, bp.noiseCoefR);

            // Parts + filtros
            float partOut[2][2] = {};
            for (int part = 0; part < 2; ++part)
            {
                float amp = v.ampEnv[part].next (bp.ampCoefA[part], bp.ampCoefD[part], bp.ampS[part], bp.ampCoefR[part]);
                float inL = 0, inR = 0, directL = 0, directR = 0;
                int input = bp.filterInput[part]; // 0 - 1 A 2 B 3 AB
                for (int osc = 0; osc < 2; ++osc)
                {
                    bool throughFilter = input == 3 || (input == 1 && osc == 0) || (input == 2 && osc == 1);
                    if (throughFilter) { inL += oscOut[part * 2 + osc][0]; inR += oscOut[part * 2 + osc][1]; }
                    else { directL += oscOut[part * 2 + osc][0]; directR += oscOut[part * 2 + osc][1]; }
                }
                if (noiseOutSel == part) { inL += noiseL; inR += noiseR; }
                float driveAmt = bp.fcDrive;
                if (driveAmt > 0.001f)
                {
                    float g = 1.0f + driveAmt * 8.0f;
                    inL = std::tanh (inL * g) * bp.fcDriveNorm;
                    inR = std::tanh (inR * g) * bp.fcDriveNorm;
                }
                float cutExp = bp.fcCutoff * 3.0f + destCutoff * 3.0f + bp.fcKeytrack * (v.note - 60) / 12.0f;
                float cutoff = bp.filterCutoff[part] * (cutExp != 0.0f ? std::exp2 (cutExp) : 1.0f);
                float reso = juce::jlimit (0.0f, 0.98f, bp.filterReso[part]
                             + bp.fcReso * 0.5f + destReso * 0.3f);
                int ftype = bp.filterType[part];
                bool slope24 = bp.filterSlope24[part];
                float fL = v.filter[part][0].next (inL, cutoff, reso, sampleRate)[(size_t) ftype];
                float fR = v.filter[part][1].next (inR, cutoff, reso, sampleRate)[(size_t) ftype];
                if (slope24 && input != 0)
                {
                    // segundo estagio aproximado (reusa estado com entrada filtrada)
                    fL = 0.7f * fL + 0.3f * v.filter[part][0].next (fL, cutoff, reso, sampleRate)[(size_t) ftype];
                    fR = 0.7f * fR + 0.3f * v.filter[part][1].next (fR, cutoff, reso, sampleRate)[(size_t) ftype];
                }
                partOut[part][0] = (directL + fL) * amp * v.velocity;
                partOut[part][1] = (directR + fR) * amp * v.velocity;
            }
            float mixL = partOut[0][0] * bp.mixA + partOut[1][0] * bp.mixB;
            float mixR = partOut[0][1] * bp.mixA + partOut[1][1] * bp.mixB;
            if (noiseOutSel >= 2) { mixL += noiseL; mixR += noiseR; }
            peakA = juce::jmax (peakA, std::abs (partOut[0][0]));
            peakB = juce::jmax (peakB, std::abs (partOut[1][0]));
            outL[i] += mixL;
            outR[i] += mixR;

            if (! v.held && v.ampEnv[0].idle() && v.ampEnv[1].idle() && v.noiseEnv.idle())
            {
                v.active = false;
                break;
            }
        }
    }
    activeVoices = voicesNow;
    if (voicesNow == 0 && ! bp.funilOn && ! bp.fxDistortOn && ! bp.fxPhaserOn && ! bp.fxChorusOn
        && ! bp.fxEqOn && ! bp.fxDelayOn && ! bp.fxReverbOn && ! bp.fxComprOn)
    {
        meterA = meterA.load() * 0.92f;
        meterB = meterB.load() * 0.92f;
        return; // parado e pelado: custo zero
    }
    meterA = juce::jmax (peakA, meterA.load() * 0.92f);
    meterB = juce::jmax (peakB, meterB.load() * 0.92f);

    processFx (buffer, numSamples);

    float mainGain = bp.mixMain * 1.2f;
    float mpan = bp.mixPan;
    float gl = mainGain * std::sqrt (0.5f * (1.0f - mpan)) * 1.4142f;
    float gr = mainGain * std::sqrt (0.5f * (1.0f + mpan)) * 1.4142f;
    for (int i = 0; i < numSamples; ++i)
    {
        outL[i] = std::tanh (outL[i] * gl);
        outR[i] = std::tanh (outR[i] * gr);
    }
}

static float shapeDistortion (float x, int type, float drive, int& hold, float& held)
{
    float g = 1.0f + drive * 24.0f;
    switch (type)
    {
        case 0: return std::tanh (x * g);                                        // Overdrive
        case 1: return juce::jlimit (-1.0f, 1.0f, x * g);                       // Hard Clip
        case 2: { float y = x * g;                                              // Foldback
                  for (int k = 0; k < 8 && (y > 1.0f || y < -1.0f); ++k) y = y > 1.0f ? 2.0f - y : -2.0f - y;
                  return y; }
        case 3: { int period = 1 + (int) (drive * 40.0f);                       // Decimate
                  if (++hold >= period) { hold = 0; held = std::round (x * 8.0f) / 8.0f; }
                  return held; }
        default: { float y = std::tanh (x * g * 0.7f);                          // Tube
                   return y + 0.15f * y * y * (x > 0 ? 1.0f : -1.0f); }
    }
}

void LowForgeProcessor::applyDistortion (float& l, float& r, float amount, float drive, float mix,
                                         int type, int mode, float loHz, float hiHz)
{
    float inL = l, inR = r;
    float wetL, wetR;
    if (mode == 0) // TOTAL
    {
        wetL = shapeDistortion (inL, type, drive * amount, decimateHold[0], decimateVal[0]);
        wetR = shapeDistortion (inR, type, drive * amount, decimateHold[1], decimateVal[1]);
    }
    else // BAND: crossover parametrico simples (LP/HP de 1 polo)
    {
        auto split = [&] (float x, int ch)
        {
            if (loHz != distCacheLo || hiHz != distCacheHi)
            {
                distCacheLo = loHz; distCacheHi = hiHz;
                distALo = 1.0f - std::exp (-2.0f * MathConstants<float>::pi * loHz / (float) sampleRate);
                distAHi = 1.0f - std::exp (-2.0f * MathConstants<float>::pi * hiHz / (float) sampleRate);
            }
            float aLo = distALo, aHi = distAHi;
            distLpState[ch] += aLo * (x - distLpState[ch]);
            distHpState[ch] += aHi * (x - distHpState[ch]);
            float lows = distLpState[ch];
            float highs = x - distHpState[ch];
            float mids = x - lows - highs;
            return std::array<float, 3> { lows, mids, highs };
        };
        auto sL = split (inL, 0), sR = split (inR, 1);
        wetL = sL[0] + shapeDistortion (sL[1], type, drive * amount, decimateHold[0], decimateVal[0]) + sL[2];
        wetR = sR[0] + shapeDistortion (sR[1], type, drive * amount, decimateHold[1], decimateVal[1]) + sR[2];
    }
    l = inL * (1.0f - mix) + wetL * mix;
    r = inR * (1.0f - mix) + wetR * mix;
}

void LowForgeProcessor::processFx (AudioBuffer<float>& buffer, int numSamples)
{
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;

    // FUNIL: cadeia repetivel antes da master
    if (bp.funilOn)
    {
        int slot = 0;
        for (int elem : funilChain)
        {
            if (slot >= 16) break;
            for (int i = 0; i < numSamples; ++i)
            {
                float l = L[i], r = R[i];
                switch (elem)
                {
                    case 0: { // Filter (LP suave)
                        float a = 0.25f;
                        funilLp[slot][0] += a * (l - funilLp[slot][0]);
                        funilLp[slot][1] += a * (r - funilLp[slot][1]);
                        l = funilLp[slot][0] * 1.4f; r = funilLp[slot][1] * 1.4f;
                        break; }
                    case 1: // EQ (presenca)
                        l = l * 1.1f; r = r * 1.1f; break;
                    case 2: // Distortion (banda dos medios)
                        applyDistortion (l, r, 0.6f, 0.6f, 0.8f, 0, 1, 300.0f, 3200.0f); break;
                    case 3: { // Delay curto
                        int len = (int) delayBuf[0].size();
                        int read = (delayPos - (int) (sampleRate * 0.28) + len) % len;
                        float dl = delayBuf[0][(size_t) read], dr = delayBuf[1][(size_t) read];
                        l += dl * 0.25f; r += dr * 0.25f;
                        break; }
                    case 4: // Reverb (mistura simples via combs compartilhados)
                        break;
                    case 5: // Chorus leve
                        l = l * 0.9f + r * 0.1f; r = r * 0.9f + l * 0.1f; break;
                    case 6: // Phaser leve
                        funilLp[slot][0] = l - 0.5f * funilLp[slot][0];
                        funilLp[slot][1] = r - 0.5f * funilLp[slot][1];
                        l = 0.5f * (l + funilLp[slot][0]);
                        r = 0.5f * (r + funilLp[slot][1]);
                        break;
                    case 7: // Compressor suave
                        l = std::tanh (l * 1.3f) * 0.85f; r = std::tanh (r * 1.3f) * 0.85f; break;
                    default: break; // FM/AM tratado nos osciladores
                }
                L[i] = l; R[i] = r;
            }
            ++slot;
        }
    }

    if (bp.fxEqOn)
        for (int b = 0; b < bp.fxEqBands; ++b)
        {
            eqBands[b][0].peaking (sampleRate, bp.fxEqFreq[b], bp.fxEqGain[b], bp.fxEqQ[b]);
            eqBands[b][1].peaking (sampleRate, bp.fxEqFreq[b], bp.fxEqGain[b], bp.fxEqQ[b]);
        }

    for (int i = 0; i < numSamples; ++i)
    {
        float l = L[i], r = R[i];

        if (bp.fxDistortOn)
            applyDistortion (l, r, bp.fxDistortAmount, bp.fxDistortDrive,
                             bp.fxDistortMix, bp.fxDistortType,
                             bp.fxDistortMode, bp.fxDistortLo, bp.fxDistortHi);

        if (bp.fxPhaserOn)
        {
            phaserPhase += (0.05 + bp.fxPhaserRate * 2.0) / sampleRate;
            float sweep = 0.5f + 0.45f * std::sin ((float) (phaserPhase * MathConstants<double>::twoPi))
                          * bp.fxPhaserDepth;
            auto ph = [&] (float x, int ch)
            {
                float y = x;
                for (int s = 0; s < 4; ++s)
                {
                    float out = -sweep * y + phaserState[ch][s];
                    phaserState[ch][s] = y + sweep * out;
                    y = out;
                }
                return y;
            };
            float mix = bp.fxPhaserMix;
            l = l * (1 - mix) + ph (l, 0) * mix;
            r = r * (1 - mix) + ph (r, 1) * mix;
        }

        if (bp.fxChorusOn)
        {
            chorusPhase += (0.1 + bp.fxChorusRate * 3.0) / sampleRate;
            chorusBuf[0][chorusPos] = l; chorusBuf[1][chorusPos] = r;
            float mod = 0.5f + 0.5f * std::sin ((float) (chorusPhase * MathConstants<double>::twoPi));
            int delaySamp = (int) ((0.008 + mod * 0.012 * bp.fxChorusDepth) * sampleRate);
            int read = (chorusPos - delaySamp + 8192) % 8192;
            float mix = bp.fxChorusMix;
            l = l * (1 - mix * 0.5f) + chorusBuf[0][read] * mix * 0.5f;
            r = r * (1 - mix * 0.5f) + chorusBuf[1][read] * mix * 0.5f;
            chorusPos = (chorusPos + 1) % 8192;
        }

        if (bp.fxEqOn)
        {
            for (int b = 0; b < bp.fxEqBands; ++b)
            {
                l = eqBands[b][0].next (l);
                r = eqBands[b][1].next (r);
            }
        }

        // Delay (com pitch nas repeticoes via leitura com taxa variavel)
        if (bp.fxDelayOn || bp.funilOn)
        {
            int len = (int) delayBuf[0].size();
            float time = bp.fxDelayTime;
            if (bp.cfgSync) time = (float) (60.0 / hostBpm * 0.75);
            int delaySamp = juce::jlimit (1, len - 2, (int) (time * sampleRate));
            float pitchRatio = bp.delayPitchRatio;
            delayPitchPhase += pitchRatio;
            if (delayPitchPhase >= 1.0f) delayPitchPhase -= 1.0f;
            int read = (delayPos - delaySamp + len) % len;
            int read2 = (read + 1) % len;
            float frac = delayPitchPhase;
            float dl = delayBuf[0][(size_t) read] * (1 - frac) + delayBuf[0][(size_t) read2] * frac;
            float dr = delayBuf[1][(size_t) read] * (1 - frac) + delayBuf[1][(size_t) read2] * frac;
            if (bp.fxDelayOn)
            {
                float fb = bp.fxDelayFeedback;
                bool pp = bp.fxDelayPingPong;
                delayBuf[0][(size_t) delayPos] = l + (pp ? dr : dl) * fb;
                delayBuf[1][(size_t) delayPos] = r + (pp ? dl : dr) * fb;
                float mix = bp.fxDelayMix;
                l += dl * mix; r += dr * mix;
            }
            else
            {
                delayBuf[0][(size_t) delayPos] = l;
                delayBuf[1][(size_t) delayPos] = r;
            }
            delayPos = (delayPos + 1) % len;
        }

        if (bp.fxReverbOn && bp.fxReverbType > 0)
        {
            int type = bp.fxReverbType; // 1 Hall 2 Room 3 Plate 4 Spring 5 Cathedral 6 Shimmer
            float size = bp.fxReverbSize, decay = bp.fxReverbDecay;
            float damp = bp.fxReverbDamping * 0.7f;
            float fb = 0.55f + decay * 0.4f;
            if (type == 2) fb *= 0.8f;
            if (type == 5) fb = juce::jmin (0.97f, fb * 1.08f);
            if (type == 4) damp = juce::jmin (0.9f, damp + 0.3f);
            float wetL = 0, wetR = 0;
            float inMono = (l + r) * 0.5f * (0.5f + size);
            for (int c = 0; c < 6; ++c)
            {
                wetL += combs[0][c].next (inMono, fb, damp);
                wetR += combs[1][c].next (inMono, fb, damp);
            }
            wetL /= 6.0f; wetR /= 6.0f;
            for (int a = 0; a < 3; ++a)
            {
                wetL = allpasses[0][a].next (wetL, 0.5f);
                wetR = allpasses[1][a].next (wetR, 0.5f);
            }
            if (type == 6) { wetL += wetR * 0.3f; wetR += wetL * 0.3f; } // shimmer aproximado
            float mix = bp.fxReverbMix;
            l += wetL * mix * 1.6f;
            r += wetR * mix * 1.6f;
        }

        if (bp.fxComprOn)
        {
            float level = juce::jmax (std::abs (l), std::abs (r));
            float atk = 0.001f + bp.fxComprAttack * 0.05f;
            float coef = level > compEnv ? atk : 0.001f;
            compEnv += (level - compEnv) * coef * 50.0f;
            float thresh = bp.comprThreshLin;
            float ratio = bp.fxComprRatio;
            float gain = 1.0f;
            if (compEnv > thresh && compEnv > 0.0001f)
                gain = std::pow (thresh / compEnv, 1.0f - 1.0f / ratio);
            float mix = bp.fxComprMix;
            l = l * (1 - mix) + l * gain * mix;
            r = r * (1 - mix) + r * gain * mix;
        }

        L[i] = l; R[i] = r;
    }
}

// ---------- Presets / bancos / settings ----------
File LowForgeProcessor::bankFile (int bank) const
{
    auto dir = File::getSpecialLocation (File::userApplicationDataDirectory)
                   .getChildFile ("LowForge").getChildFile ("Banks");
    dir.createDirectory();
    return dir.getChildFile ("Bank" + String (bank + 1) + ".xml");
}

File LowForgeProcessor::settingsFile() const
{
    auto dir = File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("LowForge");
    dir.createDirectory();
    return dir.getChildFile ("settings.xml");
}

void LowForgeProcessor::saveSettings()
{
    XmlElement xml ("LowForgeSettings");
    xml.setAttribute ("languageChosen", languageChosen ? 1 : 0);
    xml.setAttribute ("language", (int) param ("cfgLanguage"));
    for (auto& kv : midiLearnMap)
    {
        auto* e = xml.createNewChildElement ("MidiLearn");
        e->setAttribute ("cc", kv.first);
        e->setAttribute ("param", kv.second);
    }
    xml.writeTo (settingsFile());
}

void LowForgeProcessor::loadSettings()
{
    if (auto xml = XmlDocument::parse (settingsFile()))
    {
        languageChosen = xml->getIntAttribute ("languageChosen", 0) != 0;
        for (auto* e : xml->getChildIterator())
            if (e->hasTagName ("MidiLearn"))
                midiLearnMap[e->getIntAttribute ("cc")] = e->getStringAttribute ("param");
    }
}

static XmlElement* slotElement (XmlElement& bank, int slot, bool create)
{
    for (auto* e : bank.getChildIterator())
        if (e->hasTagName ("Preset") && e->getIntAttribute ("slot") == slot)
            return e;
    if (! create) return nullptr;
    auto* e = bank.createNewChildElement ("Preset");
    e->setAttribute ("slot", slot);
    return e;
}

void LowForgeProcessor::savePresetToSlot()
{
    auto file = bankFile (currentBank);
    std::unique_ptr<XmlElement> bank;
    if (file.existsAsFile()) bank = XmlDocument::parse (file);
    if (bank == nullptr) bank = std::make_unique<XmlElement> ("LowForgeBank");
    auto* slot = slotElement (*bank, currentSlot, true);
    slot->deleteAllChildElements();
    slot->setAttribute ("name", presetName);
    if (auto state = apvts.copyState().createXml())
        slot->addChildElement (state.release());
    auto* funil = slot->createNewChildElement ("Funil");
    for (int e : funilChain) funil->createNewChildElement ("Elem")->setAttribute ("id", e);
    bank->writeTo (file);
}

void LowForgeProcessor::loadPresetFromSlot()
{
    auto file = bankFile (currentBank);
    if (! file.existsAsFile()) return;
    auto bank = XmlDocument::parse (file);
    if (bank == nullptr) return;
    auto* slot = slotElement (*bank, currentSlot, false);
    if (slot == nullptr) return;
    presetName = slot->getStringAttribute ("name", "Init Preset");
    for (auto* e : slot->getChildIterator())
    {
        if (e->hasTagName ("Funil"))
        {
            funilChain.clear();
            for (auto* el : e->getChildIterator()) funilChain.push_back (el->getIntAttribute ("id"));
        }
        else if (e->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (ValueTree::fromXml (*e));
        }
    }
}

void LowForgeProcessor::initPreset()
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    funilChain = { 0, 1, 2, 3, 2 };
    presetName = "Init Preset";
}

void LowForgeProcessor::setCurrentProgram (int index)
{
    currentSlot = juce::jlimit (0, 127, index);
    loadPresetFromSlot();
}

const String LowForgeProcessor::getProgramName (int index)
{
    if (index == currentSlot) return presetName;
    return "Preset " + String (index + 1);
}

void LowForgeProcessor::changeProgramName (int, const String& name) { presetName = name; }

void LowForgeProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("bank", currentBank, nullptr);
    state.setProperty ("slot", currentSlot, nullptr);
    state.setProperty ("presetName", presetName, nullptr);
    String chain;
    for (int e : funilChain) chain += String (e) + ",";
    state.setProperty ("funilChain", chain, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void LowForgeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto tree = ValueTree::fromXml (*xml);
        currentBank = (int) tree.getProperty ("bank", 0);
        currentSlot = (int) tree.getProperty ("slot", 0);
        presetName = tree.getProperty ("presetName", "Init Preset").toString();
        funilChain.clear();
        for (auto tok : StringArray::fromTokens (tree.getProperty ("funilChain", "").toString(), ",", ""))
            if (tok.isNotEmpty()) funilChain.push_back (tok.getIntValue());
        if (funilChain.empty()) funilChain = { 0, 1, 2, 3, 2 };
        apvts.replaceState (tree);
    }
}

AudioProcessorEditor* LowForgeProcessor::createEditor()
{
    return new LowForgeEditor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LowForgeProcessor();
}
