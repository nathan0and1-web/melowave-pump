#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

static AudioProcessorValueTreeState::ParameterLayout makeLayout() {
    AudioProcessorValueTreeState::ParameterLayout layout;
    auto pct = [](const char* id, const char* name, float def) {
        return std::make_unique<AudioParameterFloat>(ParameterID{id,1}, String::fromUTF8(name), NormalisableRange<float>(0.f,100.f,0.1f), def,
            AudioParameterFloatAttributes().withLabel("%"));
    };
    layout.add(pct("mix","Mix",80.f));
    StringArray shapes; for(int i=0;i<melowave::PumpEngine::kNumShapes;i++) shapes.add(melowave::PumpEngine::shapeName(i));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"shape",1},"Forme",shapes,0));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{"curve",1},"Courbe",NormalisableRange<float>(-100.f,100.f,0.1f),0.f));
    StringArray rates; for(int i=0;i<melowave::PumpEngine::kNumRates;i++) rates.add(melowave::PumpEngine::rateName(i));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"rate",1},"Rythme",rates,2));
    layout.add(std::make_unique<AudioParameterChoice>(ParameterID{"mode",1},"Mode",StringArray{"Sync","Sidechain","MIDI"},0));
    layout.add(pct("smooth","Lissage",20.f));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{"shift",1},String::fromUTF8("Décalage"),NormalisableRange<float>(-25.f,25.f,0.1f),0.f,AudioParameterFloatAttributes().withLabel("%")));
    layout.add(std::make_unique<AudioParameterFloat>(ParameterID{"threshold",1},"Seuil SC",NormalisableRange<float>(-60.f,0.f,0.1f),-24.f,AudioParameterFloatAttributes().withLabel("dB")));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{"multiband",1},"Multibande",false));
    layout.add(pct("lowAmt","Graves",100.f)); layout.add(pct("midAmt","Médiums",100.f)); layout.add(pct("highAmt","Aigus",100.f));
    const float defs[8]={0.f,0.06f,0.18f,0.35f,0.55f,0.74f,0.9f,1.f};
    for(int i=0;i<8;i++) layout.add(std::make_unique<AudioParameterFloat>(ParameterID{"p"+String(i+1),1},"Point "+String(i+1),NormalisableRange<float>(0.f,1.f,0.001f),defs[i]));
    layout.add(std::make_unique<AudioParameterBool>(ParameterID{"bypass",1},"Bypass",false));
    return layout;
}

MeloWavePumpProcessor::MeloWavePumpProcessor()
    : AudioProcessor(BusesProperties().withInput("Input",AudioChannelSet::stereo(),true)
                                      .withOutput("Output",AudioChannelSet::stereo(),true)
                                      .withInput("Sidechain",AudioChannelSet::stereo(),false)),
      apvts(*this,nullptr,"PARAMETERS",makeLayout()) {
    license.reverifyIfNeeded();
}
MeloWavePumpProcessor::~MeloWavePumpProcessor() {}

bool MeloWavePumpProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const {
    auto mainIn = layouts.getMainInputChannelSet();
    auto mainOut = layouts.getMainOutputChannelSet();
    if (mainOut != AudioChannelSet::stereo() && mainOut != AudioChannelSet::mono()) return false;
    if (mainIn != mainOut) return false;
    auto sc = layouts.getChannelSet(true,1);
    if (!sc.isDisabled() && sc != AudioChannelSet::stereo() && sc != AudioChannelSet::mono()) return false;
    return true;
}
void MeloWavePumpProcessor::prepareToPlay(double sr,int){ engine.prepare(sr); setLatencySamples(0); }
melowave::PumpParams MeloWavePumpProcessor::readParams(){
    melowave::PumpParams p;
    auto get=[&](const char* id){ return apvts.getRawParameterValue(id)->load(); };
    p.mix=get("mix")/100.f; p.shape=(int)get("shape"); p.curve=get("curve");
    p.rateBeats=melowave::PumpEngine::rateBeatsForIndex((int)get("rate"));
    p.mode=(int)get("mode"); p.smooth01=get("smooth")/100.f; p.shiftPct=get("shift");
    p.thresholdDb=get("threshold"); p.multiband=get("multiband")>0.5f;
    p.lowAmt=get("lowAmt")/100.f; p.midAmt=get("midAmt")/100.f; p.highAmt=get("highAmt")/100.f;
    for(int i=0;i<8;i++) p.custom[(size_t)i]=get(("p"+String(i+1)).toRawUTF8());
    p.bpm=uiBpm.load();
    return p;
}
void MeloWavePumpProcessor::processBlock(AudioBuffer<float>& buffer, MidiBuffer& midi){
    ScopedNoDenormals noDenormals;
    auto mainOut = getBusBuffer(buffer,false,0);
    const int numCh = mainOut.getNumChannels();
    const int num = mainOut.getNumSamples();
    // peaks in
    float inPeak=0; for(int c=0;c<numCh;c++) inPeak=jmax(inPeak, mainOut.getMagnitude(c,0,num));
    uiInPeak.store(jmax(inPeak, uiInPeak.load()*0.92f));
    bool bypassed = apvts.getRawParameterValue("bypass")->load()>0.5f;
    bool usable = license.isFullyUsable();
    if (bypassed || !usable) {
        // Soft bypass: audio passes unducked (trial expired / bypass). No silence, no noise.
        uiOutPeak.store(uiInPeak.load()); uiGain.store(1.f);
        return;
    }
    // Host info
    double bpm=128, ppq=0; bool playing=false, hasPpq=false;
    if (auto* ph=getPlayHead()) {
        if (auto pos=ph->getPosition()) {
            if (pos->getBpm()) bpm=*pos->getBpm();
            if (pos->getPpqPosition()) { ppq=*pos->getPpqPosition(); hasPpq=true; }
            playing=pos->getIsPlaying();
        }
    }
    uiBpm.store((float)bpm); uiPlaying.store(playing);
    auto params=readParams(); params.bpm=(float)bpm; engine.setParams(params);
    engine.setHostInfo(ppq,bpm,playing,hasPpq);
    // MIDI retrigger
    if (params.mode==2) {
        for (auto m : midi) if (m.getMessage().isNoteOn()) engine.retrigger();
    }
    // Sidechain bus
    const float* scL=nullptr; const float* scR=nullptr;
    if (getBusCount(true)>1) {
        auto sc=getBusBuffer(buffer,true,1);
        if (sc.getNumChannels()>0) { scL=sc.getReadPointer(0); scR=sc.getNumChannels()>1?sc.getReadPointer(1):scL; }
    }
    float* L=mainOut.getWritePointer(0);
    float* R=numCh>1?mainOut.getWritePointer(1):nullptr;
    if (R) engine.processBlock(L,R,scL,scR,num);
    else { // mono: process as dual-mono into L
        for(int i=0;i<num;i++){ float oL,oR; engine.processSample(L[i],L[i],scL?scL[i]:0.f,scR?scR[i]:0.f,oL,oR); L[i]=oL; }
    }
    float outPeak=0; for(int c=0;c<numCh;c++) outPeak=jmax(outPeak, mainOut.getMagnitude(c,0,num));
    uiOutPeak.store(jmax(outPeak, uiOutPeak.load()*0.92f));
    uiPhase.store(engine.getPhase()); uiGain.store(engine.getCurrentGain());
}
void MeloWavePumpProcessor::applyPreset(int index){
    if(index<0||index>=mwpump::kNumPresets) return;
    currentPreset=index; const auto& pr=mwpump::kPresets[index];
    auto set=[&](const char* id,float v){ if(auto* par=apvts.getParameter(id)) par->setValueNotifyingHost(par->convertTo0to1(v)); };
    set("mix",pr.mix); set("shape",(float)pr.shape); set("curve",pr.curve); set("rate",(float)pr.rate);
    set("mode",(float)pr.mode); set("smooth",pr.smooth); set("shift",pr.shift); set("threshold",pr.threshold);
    set("multiband",pr.multiband?1.f:0.f); set("lowAmt",pr.low); set("midAmt",pr.mid); set("highAmt",pr.high);
}
void MeloWavePumpProcessor::setCurrentProgram(int i){ applyPreset(i); }
const String MeloWavePumpProcessor::getProgramName(int i){ return (i>=0&&i<mwpump::kNumPresets)?mwpump::kPresets[i].name:""; }
void MeloWavePumpProcessor::getStateInformation(MemoryBlock& d){ if(auto xml=apvts.copyState().createXml()) copyXmlToBinary(*xml,d); }
void MeloWavePumpProcessor::setStateInformation(const void* data,int size){ if(auto xml=getXmlFromBinary(data,size)) apvts.replaceState(ValueTree::fromXml(*xml)); }
AudioProcessorEditor* MeloWavePumpProcessor::createEditor(){ return new MeloWavePumpEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter(){ return new MeloWavePumpProcessor(); }
