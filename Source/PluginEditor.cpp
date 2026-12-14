#include "PluginEditor.h"

MelodyEditor::MelodyEditor (MelodyProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    setSize (560, 380);

    auto setupKnob = [this] (juce::Slider& s, juce::Label& l, const juce::String& text)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
        addAndMakeVisible (s);

        l.setText (text, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    };

    setupKnob (ganhoSl,   ganhoLb,   "Ganho (dB)");
    setupKnob (inicioSl,  inicioLb,  "Sens. inicio");
    setupKnob (sustainSl, sustainLb, "Sens. sustain");
    setupKnob (notaMinSl, notaMinLb, "Nota minima (ms)");

    ganhoAt   = std::make_unique<SliderAtt> (proc.apvts, "ganho",       ganhoSl);
    inicioAt  = std::make_unique<SliderAtt> (proc.apvts, "sensInicio",  inicioSl);
    sustainAt = std::make_unique<SliderAtt> (proc.apvts, "sensSustain", sustainSl);
    notaMinAt = std::make_unique<SliderAtt> (proc.apvts, "notaMinMs",   notaMinSl);

    for (auto* b : { &gravarBtn, &pararBtn, &limparBtn, &salvarBtn })
        addAndMakeVisible (*b);

    gravarBtn.onClick = [this] { proc.startRecording(); };
    pararBtn.onClick  = [this] { proc.stopRecording(); };
    limparBtn.onClick = [this] { proc.clearRecording(); };

    salvarBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> (
            "Salvar gravacao",
            juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("gravacao.wav"),
            "*.wav");

        const auto flags = juce::FileBrowserComponent::saveMode
                         | juce::FileBrowserComponent::canSelectFiles
                         | juce::FileBrowserComponent::warnAboutOverwriting;

        chooser->launchAsync (flags, [this] (const juce::FileChooser& fc)
        {
            const auto file = fc.getResult();
            if (file != juce::File())
                proc.saveToWav (file);
        });
    };

    statusLb.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (statusLb);

    startTimerHz (30);
}

MelodyEditor::~MelodyEditor()
{
    stopTimer();
}

void MelodyEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e2128));

    g.setColour (juce::Colours::white);
    g.setFont (juce::Font (22.0f, juce::Font::bold));
    g.drawText ("Melody Extractor", getLocalBounds().removeFromTop (40), juce::Justification::centred);

    // Medidor de nivel (mostra o sinal ja com o ganho aplicado)
    auto area = juce::Rectangle<int> (20, 48, getWidth() - 40, 16);
    g.setColour (juce::Colour (0xff2e333d));
    g.fillRoundedRectangle (area.toFloat(), 4.0f);

    const float db   = juce::Decibels::gainToDecibels (meter, -60.0f);
    const float frac = juce::jmap (db, -60.0f, 0.0f, 0.0f, 1.0f);

    g.setColour (frac > 0.95f ? juce::Colours::red : juce::Colour (0xff4cc38a));
    g.fillRoundedRectangle (area.toFloat().withWidth (area.getWidth() * juce::jlimit (0.0f, 1.0f, frac)), 4.0f);

    g.setColour (juce::Colours::grey);
    g.setFont (juce::Font (12.0f));
    g.drawText ("Etapa 1: gravacao. A analise de notas, BPM e tom entra na Etapa 2.",
                getLocalBounds().removeFromBottom (24), juce::Justification::centred);
}

void MelodyEditor::resized()
{
    auto area = getLocalBounds().reduced (20);
    area.removeFromTop (50); // titulo + medidor

    auto botoes = area.removeFromTop (36);
    const int bw = botoes.getWidth() / 4;
    gravarBtn.setBounds (botoes.removeFromLeft (bw).reduced (4));
    pararBtn.setBounds  (botoes.removeFromLeft (bw).reduced (4));
    limparBtn.setBounds (botoes.removeFromLeft (bw).reduced (4));
    salvarBtn.setBounds (botoes.reduced (4));

    statusLb.setBounds (area.removeFromTop (30));

    area.removeFromBottom (24);
    const int kw = area.getWidth() / 4;

    auto place = [&] (juce::Slider& s, juce::Label& l)
    {
        auto col = area.removeFromLeft (kw);
        l.setBounds (col.removeFromTop (20));
        s.setBounds (col.reduced (6));
    };

    place (ganhoSl,   ganhoLb);
    place (inicioSl,  inicioLb);
    place (sustainSl, sustainLb);
    place (notaMinSl, notaMinLb);
}

void MelodyEditor::timerCallback()
{
    meter = juce::jmax (proc.getLevel(), meter * 0.85f);

    const bool rec = proc.isRecording();
    const double secs = proc.getRecordedSeconds();

    gravarBtn.setEnabled (! rec);
    pararBtn.setEnabled (rec);
    limparBtn.setEnabled (! rec && secs > 0.0);
    salvarBtn.setEnabled (! rec && secs > 0.0);

    if (rec)
        statusLb.setText ("Gravando... " + juce::String (secs, 1) + " s", juce::dontSendNotification);
    else if (secs > 0.0)
        statusLb.setText ("Gravacao pronta: " + juce::String (secs, 1) + " s", juce::dontSendNotification);
    else
        statusLb.setText ("Pronto. Toque a musica no FL Studio e clique em Gravar.", juce::dontSendNotification);

    repaint();
}
