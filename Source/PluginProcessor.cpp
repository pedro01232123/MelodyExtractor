#include "PluginProcessor.h"
#include "PluginEditor.h"

MelodyProcessor::MelodyProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    ganhoParam = apvts.getRawParameterValue ("ganho");
}

juce::AudioProcessorValueTreeState::ParameterLayout MelodyProcessor::createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Ganho aplicado ao áudio gravado (não altera o som que sai do plugin)
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ganho", 1 }, "Ganho (dB)",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f));

    // Sensibilidade de início de nota (menor = detecta mais notas). Usada na Etapa 2.
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sensInicio", 1 }, "Sens. inicio",
        juce::NormalisableRange<float> (0.1f, 0.9f, 0.01f), 0.5f));

    // Sensibilidade de sustentação da nota (menor = notas mais longas). Usada na Etapa 2.
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "sensSustain", 1 }, "Sens. sustain",
        juce::NormalisableRange<float> (0.1f, 0.9f, 0.01f), 0.3f));

    // Duração mínima de nota em milissegundos. Usada na Etapa 2.
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "notaMinMs", 1 }, "Nota minima (ms)",
        juce::NormalisableRange<float> (20.0f, 500.0f, 1.0f), 128.0f));

    return { params.begin(), params.end() };
}

void MelodyProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    currentSampleRate = sampleRate;
    recording = false;
    writePos = 0;
    recorded.setSize (1, (int) (sampleRate * maxSeconds));
    recorded.clear();
}

bool MelodyProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();

    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;

    return out == layouts.getMainInputChannelSet();
}

void MelodyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples  = buffer.getNumSamples();
    const int numChannels = buffer.getNumChannels();

    const float gainLin = juce::Decibels::decibelsToGain (ganhoParam->load());
    const bool  rec     = recording.load();
    const int   cap     = recorded.getNumSamples();
    int         pos     = writePos.load();
    float       peak    = 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < numChannels; ++ch)
            mono += buffer.getReadPointer (ch)[i];
        mono /= (float) juce::jmax (1, numChannels);

        const float v = juce::jlimit (-1.0f, 1.0f, mono * gainLin);
        peak = juce::jmax (peak, std::abs (v));

        if (rec && pos < cap)
            recorded.setSample (0, pos++, v);
    }

    if (rec)
    {
        writePos.store (pos);
        if (pos >= cap)
            recording = false; // chegou no limite de 5 minutos
    }

    level.store (peak);

    // O áudio original passa direto, sem nenhuma alteração.
}

void MelodyProcessor::startRecording()
{
    writePos = 0;
    recording = true;
}

void MelodyProcessor::stopRecording()
{
    recording = false;
}

void MelodyProcessor::clearRecording()
{
    recording = false;
    writePos = 0;
}

double MelodyProcessor::getRecordedSeconds() const
{
    return (double) writePos.load() / currentSampleRate;
}

bool MelodyProcessor::saveToWav (const juce::File& file)
{
    const int n = writePos.load();
    if (n <= 0 || recording.load())
        return false;

    file.deleteFile();
    auto stream = std::make_unique<juce::FileOutputStream> (file);
    if (! stream->openedOk())
        return false;

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer (
        wav.createWriterFor (stream.get(), currentSampleRate, 1, 24, {}, 0));

    if (writer == nullptr)
        return false;

    stream.release(); // o writer passa a ser dono do stream

    return writer->writeFromAudioSampleBuffer (recorded, 0, n);
}

juce::AudioProcessorEditor* MelodyProcessor::createEditor()
{
    return new MelodyEditor (*this);
}

void MelodyProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void MelodyProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MelodyProcessor();
}
