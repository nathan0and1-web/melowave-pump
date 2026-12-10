#include "PluginEditor.h"
#include "LicenseConfig.h"
using namespace juce;

static const Colour kBg{0xff12141c}, kPanel{0xff1a1e2c}, kAccent{0xff22d3ee}, kAccent2{0xffa78bfa}, kText{0xffe8eaf2}, kMuted{0xff8a90a6};

// ---------- CurveComponent ----------
Rectangle<float> CurveComponent::plotArea() const { return getLocalBounds().toFloat().reduced(28.f,18.f); }
float CurveComponent::tToX(float t) const { auto a=plotArea(); return a.getX()+t*a.getWidth(); }
float CurveComponent::xToT(float x) const { auto a=plotArea(); return jlimit(0.f,1.f,(x-a.getX())/a.getWidth()); }
float CurveComponent::gainToY(float g) const { auto a=plotArea(); return a.getBottom()-jlimit(0.f,1.1f,g)/1.1f*a.getHeight(); }
float CurveComponent::yToGain(float y) const { auto a=plotArea(); return jlimit(0.f,1.f,(a.getBottom()-y)/a.getHeight()*1.1f); }
void CurveComponent::setPoint(int i,float v){
    if(auto* par=proc.apvts.getParameter("p"+String(i+1))) par->setValueNotifyingHost(par->convertTo0to1(jlimit(0.f,1.f,v)));
}
void CurveComponent::switchToCustomCopyingCurve(float tClicked,float gainClicked){
    auto p=proc.currentParams();
    for(int i=0;i<8;i++){
        float t=(float)i/7.f;
        float g=melowave::PumpEngine::shapeGain(p.shape, melowave::PumpEngine::applyCurve(t,p.curve), p.custom);
        setPoint(i,g);
    }
    if(auto* par=proc.apvts.getParameter("shape")) par->setValueNotifyingHost(par->convertTo0to1(12.f));
    int nearest=(int)std::round(tClicked*7.f); setPoint(nearest,gainClicked); dragPoint=nearest;
}
void CurveComponent::mouseDown(const MouseEvent& e){
    auto p=proc.currentParams(); float t=xToT((float)e.x); float g=yToGain((float)e.y);
    if(p.shape==12){
        int nearest=(int)std::round(t*7.f);
        if(std::abs(tToX((float)nearest/7.f)-(float)e.x)<26.f){ dragPoint=nearest; setPoint(nearest,g); }
        else dragPoint=-1;
    } else switchToCustomCopyingCurve(t,g);
    repaint();
}
void CurveComponent::mouseDrag(const MouseEvent& e){ if(dragPoint>=0){ setPoint(dragPoint,yToGain((float)e.y)); repaint(); } }
void CurveComponent::paint(Graphics& g){
    auto area=plotArea();
    g.setColour(kPanel); g.fillRoundedRectangle(getLocalBounds().toFloat(),8.f);
    g.setColour(Colour(0xff2a2f45));
    // horizontal dB grid: 0,-3,-6,-12,-24 dB approx gains 1,.71,.5,.25,.06
    const float gains[]={1.f,0.71f,0.5f,0.25f,0.06f}; const char* labs[]={"0","-3","-6","-12","-24"};
    g.setFont(10.f);
    for(int i=0;i<5;i++){ float y=gainToY(gains[i]); g.drawHorizontalLine((int)y,area.getX(),area.getRight()); g.setColour(kMuted); g.drawText(labs[i],2,(int)y-6,24,12,Justification::centredRight); g.setColour(Colour(0xff2a2f45)); }
    // vertical time grid: beats depending on rate
    auto p=proc.currentParams(); int beats=jmax(1,(int)std::round(p.rateBeats));
    for(int i=0;i<=beats*4;i++){ float x=area.getX()+area.getWidth()*(float)i/(float)(beats*4); g.drawVerticalLine((int)x,area.getY(),area.getBottom()); }
    // curve path (final gain with mix)
    Path path; Path fill;
    for(int px=0;px<=(int)area.getWidth();px++){
        float t=(float)px/area.getWidth();
        float gg=1.f-p.mix*(1.f-melowave::PumpEngine::shapeGain(p.shape, melowave::PumpEngine::applyCurve(t,p.curve), p.custom));
        float x=area.getX()+(float)px, y=gainToY(gg);
        if(px==0){ path.startNewSubPath(x,y); fill.startNewSubPath(x,area.getBottom()); fill.lineTo(x,y); }
        else { path.lineTo(x,y); fill.lineTo(x,y); }
    }
    fill.lineTo(area.getRight(),area.getBottom()); fill.closeSubPath();
    g.setColour(kAccent.withAlpha(0.18f)); g.fillPath(fill);
    g.setColour(kAccent); g.strokePath(path,PathStrokeType(2.5f));
    // custom points
    if(p.shape==12){
        for(int i=0;i<8;i++){ float x=tToX((float)i/7.f), y=gainToY(1.f-p.mix*(1.f-p.custom[(size_t)i]));
            g.setColour(kAccent2); g.fillEllipse(x-6,y-6,12,12); g.setColour(Colours::white); g.drawEllipse(x-6,y-6,12,12,1.5f); }
    }
    // playhead
    float ph=proc.uiPhase.load(); float x=tToX(ph);
    g.setColour(Colours::white.withAlpha(0.85f)); g.drawVerticalLine((int)x,area.getY(),area.getBottom());
    float curY=gainToY(proc.uiGain.load()); g.setColour(kAccent2); g.fillEllipse(x-4,curY-4,8,8);
    g.setColour(kMuted); g.setFont(10.f);
    g.drawText("Clique la courbe pour passer en Custom", area.getX(), getHeight()-16.f, area.getWidth(), 12, Justification::centred);
}

// ---------- Editor ----------
void MeloWavePumpEditor::setupSlider(Slider& s,const String& name){
    s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(Slider::TextBoxBelow,false,64,16);
    s.setName(name); addAndMakeVisible(s);
}
MeloWavePumpEditor::MeloWavePumpEditor(MeloWavePumpProcessor& p): AudioProcessorEditor(p), proc(p), curve(p) {
    setLookAndFeel(&lnf);
    lnf.setColour(Slider::rotarySliderFillColourId,kAccent); lnf.setColour(Slider::thumbColourId,kAccent2);
    lnf.setColour(Label::textColourId,kText); lnf.setColour(TextButton::buttonColourId,kPanel);
    lnf.setColour(TextButton::textColourOffId,kText); lnf.setColour(ComboBox::backgroundColourId,kPanel);
    lnf.setColour(ComboBox::textColourId,kText); lnf.setColour(ToggleButton::textColourId,kText);
    title.setFont(Font(24.f,Font::bold)); title.setColour(Label::textColourId,kAccent); addAndMakeVisible(title);
    addAndMakeVisible(curve);
    setupSlider(mixS,"Mix"); setupSlider(curveS,"Courbe"); setupSlider(smoothS,"Lissage"); setupSlider(shiftS,String::fromUTF8("Décalage"));
    threshS.setSliderStyle(Slider::LinearHorizontal); threshS.setTextBoxStyle(Slider::TextBoxRight,false,60,16); addAndMakeVisible(threshS);
    setupSlider(lowS,"Graves"); setupSlider(midS,String::fromUTF8("Médiums")); setupSlider(highS,"Aigus");
    for(int i=0;i<melowave::PumpEngine::kNumShapes;i++) shapeBox.addItem(melowave::PumpEngine::shapeName(i),i+1);
    for(int i=0;i<melowave::PumpEngine::kNumRates;i++) rateBox.addItem(melowave::PumpEngine::rateName(i),i+1);
    modeBox.addItemList({"Sync","Sidechain","MIDI"},1);
    addAndMakeVisible(shapeBox); addAndMakeVisible(rateBox); addAndMakeVisible(modeBox);
    addAndMakeVisible(prevShape); addAndMakeVisible(nextShape); addAndMakeVisible(bypassBtn); addAndMakeVisible(multiBtn);
    prevShape.onClick=[this]{ int v=jmax(0,shapeBox.getSelectedItemIndex()-1); shapeBox.setSelectedItemIndex(v,sendNotification); };
    nextShape.onClick=[this]{ int v=jmin(melowave::PumpEngine::kNumShapes-1,shapeBox.getSelectedItemIndex()+1); shapeBox.setSelectedItemIndex(v,sendNotification); };
    for(int i=0;i<mwpump::kNumPresets;i++){ auto b=std::make_unique<TextButton>(mwpump::kPresets[i].name); int idx=i; b->onClick=[this,idx]{ proc.applyPreset(idx); }; addAndMakeVisible(*b); presetBtns.push_back(std::move(b)); }
    auto& ap=proc.apvts;
    mixA=std::make_unique<SAtt>(ap,"mix",mixS); curveA=std::make_unique<SAtt>(ap,"curve",curveS);
    smoothA=std::make_unique<SAtt>(ap,"smooth",smoothS); shiftA=std::make_unique<SAtt>(ap,"shift",shiftS);
    threshA=std::make_unique<SAtt>(ap,"threshold",threshS);
    lowA=std::make_unique<SAtt>(ap,"lowAmt",lowS); midA=std::make_unique<SAtt>(ap,"midAmt",midS); highA=std::make_unique<SAtt>(ap,"highAmt",highS);
    shapeA=std::make_unique<CAtt>(ap,"shape",shapeBox); rateA=std::make_unique<CAtt>(ap,"rate",rateBox); modeA=std::make_unique<CAtt>(ap,"mode",modeBox);
    multiA=std::make_unique<BAtt>(ap,"multiband",multiBtn); bypassA=std::make_unique<BAtt>(ap,"bypass",bypassBtn);
    addAndMakeVisible(bpmLabel); addAndMakeVisible(grLabel);
    // licence panel
    addAndMakeVisible(licenseLabel); addAndMakeVisible(licenseError);
    licenseLabel.setFont(13.f); licenseError.setFont(11.f); licenseError.setColour(Label::textColourId,Colour(0xfff87171));
    keyEditor.setTextToShowWhenEmpty(String::fromUTF8("Clé de licence MWP2.… (reçue par e-mail)"),Colours::grey); addAndMakeVisible(keyEditor);
    addAndMakeVisible(activateBtn); addAndMakeVisible(buyBtn);
    activateBtn.onClick=[this]{ proc.license.activateWithKey(keyEditor.getText()); updateLicenseUI(); };
    buyBtn.onClick=[]{ URL(mwpump::licenseconfig::PAYHIP_PRODUCT_URL).launchInDefaultBrowser(); };
    // slider captions (French)
    auto cap=[this](Label& l,const char* t){ l.setText(String::fromUTF8(t),dontSendNotification); l.setFont(11.f); l.setJustificationType(Justification::centred); addAndMakeVisible(l); };
    cap(mixLab,"Mix"); cap(curveLab,"Courbe"); cap(smoothLab,"Lissage"); cap(shiftLab,"Décalage");
    cap(threshLab,"Seuil SC"); cap(lowLab,"Graves"); cap(midLab,"Médiums"); cap(highLab,"Aigus");
    proc.license.addChangeListener(this);
    setResizable(true,true); setResizeLimits(760,480,1400,900); setSize(920,560);
    updateLicenseUI(); startTimerHz(30);
}
MeloWavePumpEditor::~MeloWavePumpEditor(){ proc.license.removeChangeListener(this); setLookAndFeel(nullptr); }
void MeloWavePumpEditor::changeListenerCallback(ChangeBroadcaster*){ updateLicenseUI(); }
void MeloWavePumpEditor::updateLicenseUI(){
    auto st=proc.license.getState();
    if(st==mwpump::LicenseState::Activated) licenseLabel.setText(String::fromUTF8("Activé — merci !"),dontSendNotification);
    else if(st==mwpump::LicenseState::TrialExpired) licenseLabel.setText(String::fromUTF8("Essai terminé — active ta licence"),dontSendNotification);
    else licenseLabel.setText("Essai J-"+String(proc.license.getTrialDaysLeft())+" (plugin complet)",dontSendNotification);
    licenseError.setText(proc.license.getLastError(),dontSendNotification);
    bool showKey = st!=mwpump::LicenseState::Activated;
    keyEditor.setVisible(showKey); activateBtn.setVisible(showKey); buyBtn.setVisible(showKey);
}
void MeloWavePumpEditor::timerCallback(){
    curve.repaint();
    bpmLabel.setText(String(proc.uiBpm.load(),1)+" BPM"+(proc.uiPlaying.load()?String::fromUTF8(" ▶"):String()),dontSendNotification);
    float g=proc.uiGain.load(); float db=g>0.001f?20.f*std::log10(g):-60.f;
    grLabel.setText(String::fromUTF8("Réduction : ")+String(db,1)+" dB",dontSendNotification);
}
void MeloWavePumpEditor::paint(Graphics& g){ g.fillAll(kBg); }
void MeloWavePumpEditor::resized(){
    auto r=getLocalBounds().reduced(12);
    auto top=r.removeFromTop(34); title.setBounds(top.removeFromLeft(260));
    bpmLabel.setBounds(top.removeFromLeft(150)); grLabel.setBounds(top.removeFromLeft(180)); bypassBtn.setBounds(top.removeFromRight(90));
    // licence strip
    auto lic=r.removeFromTop(30);
    licenseLabel.setBounds(lic.removeFromLeft(230)); keyEditor.setBounds(lic.removeFromLeft(250));
    activateBtn.setBounds(lic.removeFromLeft(90)); buyBtn.setBounds(lic.removeFromLeft(170));
    auto lic2=r.removeFromTop(16); licenseError.setBounds(lic2);
    // presets row
    auto pr=r.removeFromTop(30); int pw=pr.getWidth()/jmax(1,(int)presetBtns.size());
    for(auto& b:presetBtns) b->setBounds(pr.removeFromLeft(pw).reduced(2));
    // curve
    curve.setBounds(r.removeFromTop((int)(r.getHeight()*0.52f)).reduced(0,4));
    // controls bottom
    auto bot=r; int colW=bot.getWidth()/8;
    auto place=[&](Label& lab,Slider& s){ auto col=bot.removeFromLeft(colW); lab.setBounds(col.removeFromTop(14)); s.setBounds(col.reduced(4)); };
    place(mixLab,mixS); place(curveLab,curveS); place(smoothLab,smoothS); place(shiftLab,shiftS);
    // shape/rate/mode column stack in remaining
    auto col=bot.removeFromLeft(colW*2);
    auto row=col.removeFromTop(28); prevShape.setBounds(row.removeFromLeft(26)); nextShape.setBounds(row.removeFromRight(26)); shapeBox.setBounds(row.reduced(2,0));
    rateBox.setBounds(col.removeFromTop(28).reduced(2)); modeBox.setBounds(col.removeFromTop(28).reduced(2));
    threshLab.setBounds(col.removeFromTop(14)); threshS.setBounds(col.removeFromTop(28).reduced(2)); multiBtn.setBounds(col.removeFromTop(24));
    place(lowLab,lowS); place(midLab,midS);
    // high slider in leftover
    highLab.setBounds(bot.removeFromTop(14)); highS.setBounds(bot.reduced(4));
}
