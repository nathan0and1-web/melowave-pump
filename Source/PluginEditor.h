#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

class CurveComponent : public juce::Component {
public:
    explicit CurveComponent(MeloWavePumpProcessor& p): proc(p){}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void refresh(){ repaint(); }
private:
    MeloWavePumpProcessor& proc; int dragPoint=-1;
    juce::Rectangle<float> plotArea() const;
    float xToT(float x) const; float yToGain(float y) const; float gainToY(float g) const; float tToX(float t) const;
    void setPoint(int i,float v);
    void switchToCustomCopyingCurve(float tClicked,float gainClicked);
};

class MeloWavePumpEditor : public juce::AudioProcessorEditor, public juce::Timer, public juce::ChangeListener {
public:
    explicit MeloWavePumpEditor(MeloWavePumpProcessor&);
    ~MeloWavePumpEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;
    void changeListenerCallback(juce::ChangeBroadcaster*) override;
private:
    MeloWavePumpProcessor& proc;
    CurveComponent curve;
    juce::Slider mixS, curveS, smoothS, shiftS, threshS, lowS, midS, highS;
    juce::ComboBox shapeBox, rateBox, modeBox;
    juce::TextButton prevShape{"<"}, nextShape{">"}, bypassBtn{"Bypass"};
    juce::ToggleButton multiBtn{"Multibande"};
    juce::Label title{"","MeloWave Pump"}, bpmLabel, grLabel, licenseLabel, licenseError;
    juce::TextEditor keyEditor;
    juce::TextButton activateBtn{"Activer"}, buyBtn{"Acheter sur Payhip"};
    juce::Label mixLab, curveLab, smoothLab, shiftLab, threshLab, lowLab, midLab, highLab;
    std::vector<std::unique_ptr<juce::TextButton>> presetBtns;
    using SAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using CAtt = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using BAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SAtt> mixA,curveA,smoothA,shiftA,threshA,lowA,midA,highA;
    std::unique_ptr<CAtt> shapeA,rateA,modeA;
    std::unique_ptr<BAtt> multiA,bypassA;
    juce::LookAndFeel_V4 lnf;
    void setupSlider(juce::Slider&, const juce::String&);
    void updateLicenseUI();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MeloWavePumpEditor)
};
