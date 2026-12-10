#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PumpEngine.h"
#include "LicenseManager.h"
#include <atomic>

namespace mwpump {
struct Preset { const char* name; float mix; int shape; float curve; int rate; int mode; float smooth; float shift; float threshold; bool multiband; float low,mid,high; };
inline const Preset kPresets[] = {
    {"EDM Classic", 90.f, 0, 0.f, 2, 0, 15.f, 0.f, -24.f, false, 100,100,100},
    {"House Groove", 75.f, 8, 10.f, 2, 0, 30.f, 0.f, -24.f, false, 100,100,100},
    {"Techno Tight", 85.f, 1, 0.f, 3, 0, 10.f, 0.f, -24.f, true, 100,80,50},
    {"Trance Pump", 95.f, 9, 0.f, 2, 0, 20.f, 0.f, -24.f, false, 100,100,100},
    {"Deep & Smooth", 65.f, 2, -20.f, 2, 0, 45.f, 0.f, -24.f, true, 100,60,30},
    {"Hardstyle Drive", 100.f, 3, 20.f, 2, 0, 5.f, 0.f, -18.f, false, 100,100,100},
    {"Subtle Glue", 35.f, 2, -30.f, 2, 1, 40.f, 0.f, -20.f, true, 70,50,30},
    {"Gate FX", 90.f, 10, 0.f, 3, 0, 8.f, 0.f, -24.f, false, 100,100,100},
};
inline constexpr int kNumPresets = 8;
} // namespace mwpump

class MeloWavePumpProcessor : public juce::AudioProcessor {
public:
    MeloWavePumpProcessor();
    ~MeloWavePumpProcessor() override;
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "MeloWave Pump"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return mwpump::kNumPresets; }
    int getCurrentProgram() override { return currentPreset; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int) override;
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return apvts.getParameter("bypass"); }

    juce::AudioProcessorValueTreeState apvts;
    mwpump::LicenseManager license;
    void applyPreset(int index);
    // UI atomics
    std::atomic<float> uiPhase{0}, uiGain{1}, uiInPeak{0}, uiOutPeak{0}, uiBpm{128};
    std::atomic<bool> uiPlaying{false};
    melowave::PumpEngine& getEngine() { return engine; }
    melowave::PumpParams currentParams() const { return engine.params(); }
private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    melowave::PumpParams readParams();
    melowave::PumpEngine engine;
    int currentPreset = 0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MeloWavePumpProcessor)
};
