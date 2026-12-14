#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class MelodyEditor : public juce::AudioProcessorEditor,
                     private juce::Timer
{
public:
    explicit MelodyEditor (MelodyProcessor&);
    ~MelodyEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    MelodyProcessor& proc;

    juce::TextButton gravarBtn { "Gravar" };
    juce::TextButton pararBtn  { "Parar" };
    juce::TextButton limparBtn { "Limpar" };
    juce::TextButton salvarBtn { "Salvar WAV" };

    juce::Slider ganhoSl, inicioSl, sustainSl, notaMinSl;
    juce::Label  ganhoLb, inicioLb, sustainLb, notaMinLb, statusLb;

    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAtt> ganhoAt, inicioAt, sustainAt, notaMinAt;

    std::unique_ptr<juce::FileChooser> chooser;
    float meter = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MelodyEditor)
};
