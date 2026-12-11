#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

VelvetLimiterProAudioProcessor::VelvetLimiterProAudioProcessor()
    : AudioProcessor (BusesProperties().withInput  ("Input",  AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VelvetLimiterPro", vlp::createLayout())
{
    pGain    = apvts.getRawParameterValue (vlp::ids::gain);
    pLook    = apvts.getRawParameterValue (vlp::ids::lookahead);
    pAttack  = apvts.getRawParameterValue (vlp::ids::attack);
    pRelease = apvts.getRawParameterValue (vlp::ids::release);
    pCeil    = apvts.getRawParameterValue (vlp::ids::ceiling);
    pLinkT   = apvts.getRawParameterValue (vlp::ids::linkTrans);
    pLinkR   = apvts.getRawParameterValue (vlp::ids::linkRelease);
    pOs      = apvts.getRawParameterValue (vlp::ids::oversampling);
    pStyle   = apvts.getRawParameterValue (vlp::ids::style);
    pDelta   = apvts.getRawParameterValue (vlp::ids::delta);

    for (int i = 0; i < kScopeCols; ++i) { scopeIn[i].store (0.0f); scopeOut[i].store (0.0f); scopeGr[i].store (0.0f); }
    for (auto& r : dryRing) r.assign ((size_t) vlp::LimiterCore::kCap, 0.0f);
}

VelvetLimiterProAudioProcessor::~VelvetLimiterProAudioProcessor() { cancelPendingUpdate(); }

bool VelvetLimiterProAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto& out = l.getMainOutputChannelSet();
    return (out == AudioChannelSet::mono() || out == AudioChannelSet::stereo()) && out == l.getMainInputChannelSet();
}

void VelvetLimiterProAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fs = sampleRate;
    maxBlock = jmax (samplesPerBlock, 64);

    os4  = std::make_unique<dsp::Oversampling<float>> (2, 2, dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    os8  = std::make_unique<dsp::Oversampling<float>> (2, 3, dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    osTp = std::make_unique<dsp::Oversampling<float>> (2, 2, dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    os4->initProcessing ((size_t) maxBlock);
    os8->initProcessing ((size_t) maxBlock);
    osTp->initProcessing ((size_t) maxBlock);

    osLatency[0] = 0;
    osLatency[1] = roundToInt (os4->getLatencyInSamples());
    osLatency[2] = roundToInt (os8->getLatencyInSamples());

    normCeil.assign ((size_t) maxBlock, 1.0f);
    inAbs   .assign ((size_t) maxBlock, 0.0f);
    gainOs  .assign ((size_t) maxBlock * 8, 1.0f);
    for (auto& r : dryRing) std::fill (r.begin(), r.end(), 0.0f);
    dryPos = 0;

    gainSm.reset (sampleRate, 0.02); gainSm.setCurrentAndTargetValue (Decibels::decibelsToGain (pGain->load()));
    ceilSm.reset (sampleRate, 0.02); ceilSm.setCurrentAndTargetValue (Decibels::decibelsToGain (pCeil->load()));
    deltaSm.reset (sampleRate, 0.015); deltaSm.setCurrentAndTargetValue (pDelta->load() > 0.5f ? 1.0f : 0.0f);

    loudness.prepare (sampleRate, 2);
    osTp->reset();

    colLen = jmax (1, roundToInt (sampleRate * 0.02));
    colCount = 0; colIn = colOut = 0.0f; colGainMin = 1.0f;

    lookBase = (int) std::lround ((double) pLook->load() * 0.001 * fs);
    activeMode = -1;
    setOversamplingMode ((int) pOs->load(), true);
}

void VelvetLimiterProAudioProcessor::setOversamplingMode (int mode, bool direct)
{
    mode = jlimit (0, 2, mode);
    activeMode = mode;
    osFactor   = mode == 0 ? 1 : (mode == 1 ? 4 : 8);
    activeOs   = mode == 0 ? nullptr : (mode == 1 ? os4.get() : os8.get());
    if (activeOs != nullptr) activeOs->reset();

    core.prepare (fs * (double) osFactor);
    for (auto& r : dryRing) std::fill (r.begin(), r.end(), 0.0f);
    refreshLatency (direct);
}

void VelvetLimiterProAudioProcessor::refreshLatency (bool direct)
{
    const int lat = lookBase + osLatency[jlimit (0, 2, activeMode)];
    if (lat == latencySamples && ! direct) return;
    latencySamples = lat;
    if (direct) setLatencySamples (lat);
    else { pendingLatency.store (lat); triggerAsyncUpdate(); }
}

void VelvetLimiterProAudioProcessor::resetMeters()
{
    tpHold.store (-100.0f);
    loudness.requestReset();
}

void VelvetLimiterProAudioProcessor::pushScopeColumn (float inPk, float outPk, float grDb)
{
    const int w = scopeWrite.load (std::memory_order_relaxed);
    scopeIn [w].store (inPk,  std::memory_order_relaxed);
    scopeOut[w].store (outPk, std::memory_order_relaxed);
    scopeGr [w].store (grDb,  std::memory_order_relaxed);
    scopeWrite.store ((w + 1) % kScopeCols, std::memory_order_release);
}

void VelvetLimiterProAudioProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();

    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, total);

    const int numCh = jmin (buffer.getNumChannels(), 2);
    if (numCh <= 0 || total <= 0 || fs <= 0.0 || os4 == nullptr) return;

    const int mode = jlimit (0, 2, (int) pOs->load());
    if (mode != activeMode) setOversamplingMode (mode, false);

    const int maxLook = (vlp::LimiterCore::kCap - 8) / osFactor;
    const int lb = jmin (maxLook, (int) std::lround ((double) pLook->load() * 0.001 * fs));
    if (lb != lookBase) { lookBase = lb; refreshLatency (false); }

    core.setParams (lookBase * osFactor, pAttack->load(), pRelease->load(), (int) pStyle->load(),
                    pLinkT->load() * 0.01f, pLinkR->load() * 0.01f);

    gainSm .setTargetValue (Decibels::decibelsToGain (pGain->load()));
    ceilSm .setTargetValue (Decibels::decibelsToGain (pCeil->load()));
    deltaSm.setTargetValue (pDelta->load() > 0.5f ? 1.0f : 0.0f);

    for (int pos = 0; pos < total; pos += maxBlock)
        processChunk (buffer, pos, jmin (maxBlock, total - pos), numCh);
}

void VelvetLimiterProAudioProcessor::processChunk (AudioBuffer<float>& buffer, int start, int n, int numCh)
{
    float* ch[2] { buffer.getWritePointer (0, start), numCh > 1 ? buffer.getWritePointer (1, start) : nullptr };
    const int mask = vlp::LimiterCore::kMask;
    const int64_t dryStart = dryPos;

    // 1) Ganancia de entrada + normalización por el ceiling (el limitador trabaja con techo = 1.0)
    for (int i = 0; i < n; ++i)
    {
        const float g = gainSm.getNextValue(), cs = ceilSm.getNextValue();
        float pk = 0.0f;
        for (int c = 0; c < numCh; ++c)
        {
            const float xg = ch[c][i] * g;
            dryRing[(size_t) c][(size_t) ((dryPos) & mask)] = xg;
            pk = jmax (pk, std::abs (xg));
            ch[c][i] = xg / cs;
        }
        normCeil[(size_t) i] = cs;
        inAbs   [(size_t) i] = pk;
        ++dryPos;
    }

    // 2) Sobremuestreo -> limitador -> diezmado
    dsp::AudioBlock<float> base (buffer.getArrayOfWritePointers(), (size_t) numCh, (size_t) start, (size_t) n);
    dsp::AudioBlock<float> osBlock = base;
    if (activeOs != nullptr) osBlock = activeOs->processSamplesUp (base);

    const int nOs = (int) osBlock.getNumSamples();
    float* o[2] { osBlock.getChannelPointer (0), numCh > 1 ? osBlock.getChannelPointer (1) : nullptr };

    for (int i = 0; i < nOs; ++i)
    {
        float in2[2] { 0.0f, 0.0f }, out2[2] { 0.0f, 0.0f }, gr = 1.0f;
        for (int c = 0; c < numCh; ++c) in2[c] = o[c][i];
        core.processFrame (in2, out2, numCh, gr);
        for (int c = 0; c < numCh; ++c) o[c][i] = out2[c];
        gainOs[(size_t) i] = gr;
    }

    if (activeOs != nullptr) activeOs->processSamplesDown (base);

    // 3) Salida limitada, medidores de nivel y osciloscopio
    float pkL = 0.0f, pkR = 0.0f, chunkGain = 1.0f;
    for (int i = 0; i < n; ++i)
    {
        const float cs = normCeil[(size_t) i];
        float outPk = 0.0f;
        for (int c = 0; c < numCh; ++c)
        {
            const float v = ch[c][i] * cs;
            ch[c][i] = v;
            outPk = jmax (outPk, std::abs (v));
        }
        pkL = jmax (pkL, std::abs (ch[0][i]));
        if (numCh > 1) pkR = jmax (pkR, std::abs (ch[1][i]));

        float gmin = 1.0f;
        for (int k = 0; k < osFactor; ++k) gmin = jmin (gmin, gainOs[(size_t) (i * osFactor + k)]);
        chunkGain = jmin (chunkGain, gmin);

        colIn = jmax (colIn, inAbs[(size_t) i]);
        colOut = jmax (colOut, outPk);
        colGainMin = jmin (colGainMin, gmin);
        if (++colCount >= colLen)
        {
            pushScopeColumn (colIn, colOut, -Decibels::gainToDecibels (colGainMin, -60.0f));
            colCount = 0; colIn = colOut = 0.0f; colGainMin = 1.0f;
        }
    }

    atomicMax (meterOutL, Decibels::gainToDecibels (pkL, -100.0f));
    atomicMax (meterOutR, Decibels::gainToDecibels (numCh > 1 ? pkR : pkL, -100.0f));
    atomicMax (meterGr, -Decibels::gainToDecibels (chunkGain, -60.0f));

    // True Peak (ITU: sobremuestreo x4 de la señal de salida)
    {
        auto up = osTp->processSamplesUp (dsp::AudioBlock<const float> (base));
        float tp = 0.0f;
        for (size_t c = 0; c < up.getNumChannels(); ++c)
        {
            const auto r = FloatVectorOperations::findMinAndMax (up.getChannelPointer (c), (int) up.getNumSamples());
            tp = jmax (tp, std::abs (r.getStart()), std::abs (r.getEnd()));
        }
        const float tpDb = Decibels::gainToDecibels (tp, -100.0f);
        atomicMax (meterTp, tpDb);
        atomicMax (tpHold, tpDb);
    }

    // Loudness (K-weighted) sobre la señal limitada
    {
        const float* rp[2] { buffer.getReadPointer (0, start), numCh > 1 ? buffer.getReadPointer (1, start) : nullptr };
        loudness.process (rp, numCh, n);
    }

    // 4) Delta / Audition: escuchar solo lo que se recorta (entrada con ganancia, alineada, menos salida)
    for (int i = 0; i < n; ++i)
    {
        const float d = deltaSm.getNextValue();
        if (d <= 0.0f) continue;
        const int64_t di = dryStart + i - (int64_t) latencySamples;
        for (int c = 0; c < numCh; ++c)
        {
            const float dry = dryRing[(size_t) c][(size_t) (di & mask)];
            const float lim = ch[c][i];
            ch[c][i] = lim + d * ((dry - lim) - lim);
        }
    }
}

AudioProcessorEditor* VelvetLimiterProAudioProcessor::createEditor() { return new VelvetLimiterProAudioProcessorEditor (*this); }

void VelvetLimiterProAudioProcessor::getStateInformation (MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary (*xml, dest);
}

void VelvetLimiterProAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (ValueTree::fromXml (*xml));
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new VelvetLimiterProAudioProcessor(); }
