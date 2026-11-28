#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

AudioProcessorValueTreeState::ParameterLayout SidekickAudioProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "mode", 1 }, "Trigger",
                 StringArray { "Internal", "Sidechain", "MIDI" }, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "rate", 1 }, "Rate",
                 StringArray { "2 Bar", "1 Bar", "1/2", "1/4", "1/8", "1/16", "1/32",
                               "1/4T", "1/8T", "1/16T", "1/4D", "1/8D" }, 3));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "preset", 1 }, "Curve Preset",
                 StringArray { "Classic Pump", "Smooth Exp", "Hard Gate", "Linear", "S-Curve",
                               "Snap", "Bounce", "Long Release", "Gate Chop" }, 0));

    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "mix", 1 }, "Mix",
                 NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "atk", 1 }, "Attack",
                 NormalisableRange<float> (0.01f, 200.0f, 0.01f, 0.3f), 1.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "rel", 1 }, "Release",
                 NormalisableRange<float> (0.01f, 1000.0f, 0.01f, 0.3f), 8.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "dur", 1 }, "Duration",
                 NormalisableRange<float> (20.0f, 2000.0f, 1.0f, 0.5f), 300.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "thresh", 1 }, "Threshold",
                 NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -30.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "out", 1 }, "Output",
                 NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "bass", 1 }, "Bass Align", false));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "zc", 1 }, "Zero Cross", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { "pol", 1 }, "Low Polarity", false));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "xover", 1 }, "Crossover",
                 NormalisableRange<float> (30.0f, 400.0f, 1.0f, 0.5f), 120.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "lowmix", 1 }, "Low Mix",
                 NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "align", 1 }, "Align",
                 NormalisableRange<float> (-50.0f, 50.0f, 0.1f), 0.0f));

    return { p.begin(), p.end() };
}

SidekickAudioProcessor::SidekickAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",     AudioChannelSet::stereo(), true)
                          .withInput  ("Sidechain", AudioChannelSet::stereo(), false)
                          .withOutput ("Output",    AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SIDEKICK", createLayout())
{
    pMode = apvts.getRawParameterValue ("mode");     pRate = apvts.getRawParameterValue ("rate");
    pPreset = apvts.getRawParameterValue ("preset"); pMix = apvts.getRawParameterValue ("mix");
    pAtk = apvts.getRawParameterValue ("atk");       pRel = apvts.getRawParameterValue ("rel");
    pDur = apvts.getRawParameterValue ("dur");       pThresh = apvts.getRawParameterValue ("thresh");
    pBass = apvts.getRawParameterValue ("bass");     pZc = apvts.getRawParameterValue ("zc");
    pPol = apvts.getRawParameterValue ("pol");       pXover = apvts.getRawParameterValue ("xover");
    pLowMix = apvts.getRawParameterValue ("lowmix"); pAlign = apvts.getRawParameterValue ("align");
    pOut = apvts.getRawParameterValue ("out");
}

bool SidekickAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainOutputChannelSet() != AudioChannelSet::stereo()) return false;
    if (l.getMainInputChannelSet() != l.getMainOutputChannelSet()) return false;
    const auto sc = l.getChannelSet (true, 1);
    return sc.isDisabled() || sc == AudioChannelSet::stereo() || sc == AudioChannelSet::mono();
}

void SidekickAudioProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    freeRunPpq = 0.0;
}

void SidekickAudioProcessor::resetCurveToPreset()
{
    curve.setPreset ((int) pPreset->load());
}

void SidekickAudioProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    auto mainBus = getBusBuffer (buffer, true, 0);
    if (mainBus.getNumChannels() < 2 || n <= 0) return;

    float* L = mainBus.getWritePointer (0);
    float* R = mainBus.getWritePointer (1);

    const float* scL = nullptr;
    const float* scR = nullptr;
    if (auto* sb = getBus (true, 1))
        if (sb->isEnabled())
        {
            auto sc = getBusBuffer (buffer, true, 1);
            if (sc.getNumChannels() > 0)
            {
                scL = sc.getReadPointer (0);
                scR = sc.getNumChannels() > 1 ? sc.getReadPointer (1) : scL;
            }
        }

    // curve preset changed from the UI -> reload the preset shape
    const int pr = (int) pPreset->load();
    if (pr != lastPreset.load())
    {
        curve.setPreset (pr);
        lastPreset = pr;
    }

    sk::Params p;
    p.mode = (int) pMode->load();
    p.mix = pMix->load() * 0.01f;
    p.lowMix = pLowMix->load() * 0.01f;
    p.atkMs = pAtk->load();
    p.relMs = pRel->load();
    p.durMs = pDur->load();
    p.threshDb = pThresh->load();
    p.xover = pXover->load();
    p.alignMs = pAlign->load();
    p.bass = pBass->load() > 0.5f;
    p.zc = pZc->load() > 0.5f;
    p.pol = pPol->load() > 0.5f;
    engine.setParams (p);

    // transport
    bool havePlayhead = false, playing = false, havePpq = false;
    double bpm = 120.0, ppq = 0.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            havePlayhead = true;
            playing = pos->getIsPlaying();
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) { ppq = *q; havePpq = true; }
        }

    const double sr = getSampleRate();
    const double beatsPerSample = bpm / (60.0 * sr);
    if (! havePlayhead) { playing = true; }               // e.g. standalone: free-run on 120 BPM
    if (! havePpq)       { ppq = freeRunPpq; freeRunPpq += n * beatsPerSample; }
    else                 { freeRunPpq = ppq; }

    const double cycleBeats = sk::kRateBeats[jlimit (0, sk::kNumRates - 1, (int) pRate->load())];
    const double inc = beatsPerSample / cycleBeats;

    // MIDI note-ons -> sample positions
    int hitPos[64]; int hitCount = 0;
    for (const auto meta : midi)
        if (meta.getMessage().isNoteOn() && hitCount < 64)
            hitPos[hitCount++] = meta.samplePosition;
    midi.clear();
    int hi = 0;

    const float outGain = Decibels::decibelsToGain (pOut->load());
    float ph = -1.0f, gn = 1.0f;

    for (int i = 0; i < n; ++i)
    {
        bool hit = false;
        while (hi < hitCount && hitPos[hi] <= i) { hit = true; ++hi; }

        double phase = -1.0;
        if (playing)
        {
            const double cycles = (ppq + i * beatsPerSample) / cycleBeats;
            phase = cycles - std::floor (cycles);
        }

        float trig;
        if (scL != nullptr) trig = 0.5f * (scL[i] + scR[i]);
        else                trig = 0.5f * (L[i] + R[i]);

        float l = L[i], r = R[i];
        engine.process (l, r, trig, hit, phase, inc, curve, ph, gn);
        L[i] = l * outGain;
        R[i] = r * outGain;
    }

    uiPhase.store (ph);
    uiGain.store (gn);
}

AudioProcessorEditor* SidekickAudioProcessor::createEditor() { return new SidekickAudioProcessorEditor (*this); }

void SidekickAudioProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<XmlElement> xml (state.createXml());
    if (xml == nullptr) return;
    String s;
    for (int i = 0; i < sk::kCurveSize; ++i) s << String (curve.get (i), 4) << ",";
    xml->setAttribute ("curve", s);
    copyXmlToBinary (*xml, destData);
}

void SidekickAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;

    apvts.replaceState (ValueTree::fromXml (*xml));

    StringArray t;
    t.addTokens (xml->getStringAttribute ("curve"), ",", "");
    if (t.size() >= sk::kCurveSize)
        for (int i = 0; i < sk::kCurveSize; ++i) curve.set (i, t[i].getFloatValue());

    lastPreset = (int) pPreset->load();   // keep the restored (possibly hand-drawn) curve
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SidekickAudioProcessor(); }
