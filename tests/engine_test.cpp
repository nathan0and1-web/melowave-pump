// MeloWave Pump - standalone DSP + licence logic tests (no JUCE)
#include "PumpEngine.h"
#include "LicenseLogic.h"
#include <cstdio>
#include <cmath>
using namespace melowave;
static int total=0, failed=0;
#define CHECK(cond,msg) do{ total++; if(!(cond)){ failed++; std::printf("FAIL %s (line %d)\n",msg,__LINE__);} else std::printf("ok   %s\n",msg);}while(0)
static bool near(float a,float b,float tol){ return std::fabs(a-b)<=tol; }

int main(){
    PumpParams p; PumpEngine e; e.prepare(44100); e.setParams(p);
    std::array<float,8> cust=p.custom;
    // endpoints classic-like shapes
    for(int s:{0,1,2,3,4,7,8,9}){
        float g0=PumpEngine::shapeGain(s,0.f,cust), g1=PumpEngine::shapeGain(s,0.999f,cust);
        char buf[64]; std::snprintf(buf,sizeof buf,"shape %d g(0) low",s); CHECK(g0<0.1f,buf);
        std::snprintf(buf,sizeof buf,"shape %d g(1-)~1",s); CHECK(near(g1,1.f,0.06f),buf);
    }
    // Classic monotonic
    bool mono=true; float prev=-1; for(int i=0;i<=100;i++){ float g=PumpEngine::shapeGain(0,i/100.f,cust); if(g<prev-1e-6f) mono=false; prev=g; }
    CHECK(mono,"Classic monotonic");
    // mix
    p.mix=0; e.setParams(p); CHECK(near(e.finalGainAt(0.f),1.f,1e-6f)&&near(e.finalGainAt(0.5f),1.f,1e-6f),"mix=0 => gain 1");
    p.mix=1; p.shape=0; p.curve=0; e.setParams(p); CHECK(near(e.finalGainAt(0.f),0.f,0.02f),"mix=1 t=0 => gain~0");
    // curve direction: positive curve exponent>1 => slower rise => lower mid gain
    p.curve=-100; e.setParams(p); float gNeg=e.envelopeGainAt(0.5f);
    p.curve=100; e.setParams(p); float gPos=e.envelopeGainAt(0.5f);
    CHECK(gPos<gNeg,"Curve + lowers mid gain, Curve - raises it");
    CHECK(near(PumpEngine::applyCurve(0.5f,100.f),std::pow(0.5f,4.f),1e-5f),"Curve exp mapping 4");
    // custom points respected
    std::array<float,8> cp{{0.1f,0.2f,0.9f,0.4f,0.4f,0.7f,0.3f,1.f}};
    bool cok=true; for(int i=0;i<8;i++) if(!near(PumpEngine::customGainAt(i/7.f,cp),cp[i],1e-5f)) cok=false;
    CHECK(cok,"Custom points respected at positions");
    // rates
    CHECK(near(PumpEngine::rateBeatsForIndex(2),1.f,1e-6f),"rate 1/4 = 1 beat");
    CHECK(near(PumpEngine::rateBeatsForIndex(5),2.f/3.f,1e-6f),"rate 1/4T = 2/3");
    // one-shot duration: mode MIDI, rate 1 beat @120bpm => 0.5s = 22050 samples
    p=PumpParams(); p.mode=2; p.bpm=120; p.rateBeats=1; p.mix=1; e.prepare(44100); e.setParams(p); e.retrigger();
    float oL,oR; int samplesToEnd=0; float firstGain=-1;
    for(int i=0;i<44100;i++){ e.processSample(1.f,1.f,0,0,oL,oR); if(i==200) firstGain=oL; if(e.getPhase()>=1.f){ samplesToEnd=i; break; } }
    CHECK(std::abs(samplesToEnd-22050)<300,"one-shot duration correct (1 beat @120bpm)");
    CHECK(firstGain<0.4f,"one-shot starts ducked");
    // retrigger restarts
    e.retrigger(); CHECK(e.getPhase()==0.f,"retrigger resets phase");
    // multiband sum ~ input at gain 1 (RMS ratio per tone)
    for(float f:{100.f,1000.f,8000.f}){
        PumpEngine mb; mb.prepare(44100);
        double inE=0,outE=0; int N=44100;
        for(int i=0;i<N;i++){ float x=std::sin(2*3.14159265f*f*i/44100.f); float y=mb.multibandSumSample(x); if(i>4410){ inE+=x*x; outE+=y*y; } }
        double ratio=std::sqrt(outE/inE); char buf[80]; std::snprintf(buf,sizeof buf,"multiband sum RMS ratio %.3f @%.0fHz",ratio,f);
        CHECK(ratio>0.8&&ratio<1.25,buf);
    }
    // sidechain detector
    p=PumpParams(); p.mode=1; p.thresholdDb=-24; e.prepare(44100); e.setParams(p);
    bool trigSilence=false; for(int i=0;i<4410;i++){ e.processSample(0.5f,0.5f,0.f,0.f,oL,oR); if(e.getPhase()>0&&e.getPhase()<1) trigSilence=true; }
    CHECK(!trigSilence,"detector: silence does not trigger");
    bool trigLoud=false; for(int i=0;i<4410;i++){ float sc=std::sin(2*3.14159265f*60*i/44100.f)*0.9f; e.processSample(0.5f,0.5f,sc,sc,oL,oR); if(e.getPhase()>0&&e.getPhase()<1) trigLoud=true; }
    CHECK(trigLoud,"detector: loud sidechain triggers");
    // smoothing bounded, no NaN, all shapes process
    bool bounded=true; for(int s=0;s<13;s++){ p=PumpParams(); p.shape=s; p.mix=1; p.multiband=(s%2==0); e.prepare(44100); e.setParams(p);
        for(int i=0;i<44100;i++){ e.processSample(std::sin(i*0.1f),std::cos(i*0.07f),0,0,oL,oR); if(!std::isfinite(oL)||!std::isfinite(oR)||e.getCurrentGain()<0||e.getCurrentGain()>1.1f) bounded=false; } }
    CHECK(bounded,"all shapes: gain bounded [0,1.1], no NaN");
    // Bounce overshoot clamped
    float mx=0; for(int i=0;i<=1000;i++) mx=std::max(mx,PumpEngine::shapeGain(5,i/1000.f,cust));
    CHECK(mx>1.0f&&mx<=1.1f,"Bounce overshoot exists and clamped to 1.1");
    // Gate & Trance & Offbeat sanity
    CHECK(PumpEngine::shapeGain(6,0.2f,cust)==0.f,"Gate closed early");
    CHECK(PumpEngine::shapeGain(11,0.5f,cust)<0.2f,"Offbeat dips at middle");
    CHECK(PumpEngine::shapeGain(11,0.f,cust)>0.8f,"Offbeat high at start");
    // sync free-run phase advances
    p=PumpParams(); p.mode=0; p.bpm=120; e.prepare(44100); e.setParams(p);
    for(int i=0;i<11025;i++) e.processSample(1,1,0,0,oL,oR);
    CHECK(near(e.getPhase(),0.5f,0.03f),"sync free-run phase ~0.5 after quarter beat-cycle");
    // ---- Licence logic (signed keys: parsing + PKCS#1, no network) ----
    using namespace mwpump::licenselogic;
    {
        std::string payload="PUMP|MWP-000123|20261210|3";
        std::vector<uint8_t> dummySig(256,0x42);
        std::string key="MWP1."+base64UrlEncode(payload)+"."+base64UrlEncode(dummySig);
        auto parsed=parseLicenseKey(key);
        CHECK(parsed.ok,"MWP1 key parses");
        CHECK(parsed.product=="PUMP"&&parsed.serial=="MWP-000123"&&parsed.activations==3,"payload fields parsed");
        CHECK(parseLicenseKey("  "+key+" ").ok,"key with surrounding spaces parses");
        CHECK(!parseLicenseKey("").ok,"empty key rejected");
        CHECK(!parseLicenseKey("MWP1-AAAA-BBBB-CCCC-DDDD").ok,"old checksum format rejected");
        CHECK(!parseLicenseKey("MWP1.!!!.AAA").ok,"invalid base64 payload rejected");
        std::string wrongProduct="MWP1."+base64UrlEncode(std::string("TUNE|MWP-000123|20261210|3"))+"."+base64UrlEncode(dummySig);
        auto wp=parseLicenseKey(wrongProduct);
        CHECK(!wp.ok&&wp.error=="product","other product rejected");
        std::string shortSig="MWP1."+base64UrlEncode(payload)+"."+base64UrlEncode(std::vector<uint8_t>(10,1));
        CHECK(!parseLicenseKey(shortSig).ok,"too-short signature rejected");
        // base64url roundtrip
        std::vector<uint8_t> raw={0,1,2,250,251,252,253,254,255,10,20};
        std::vector<uint8_t> back; CHECK(base64UrlDecode(base64UrlEncode(raw),back)&&back==raw,"base64url roundtrip");
        // PKCS#1 block build/verify roundtrip
        auto em=buildPkcs1Sha256Block(payload,256);
        CHECK(em.size()==256&&em[0]==0&&em[1]==1,"PKCS1 block shape");
        CHECK(verifyPkcs1Sha256(em,payload),"PKCS1 block verifies");
        CHECK(!verifyPkcs1Sha256(em,"PUMP|MWP-999999|20261210|3"),"PKCS1 block rejects other payload");
        auto emBad=em; emBad[100]^=0xff;
        CHECK(!verifyPkcs1Sha256(emBad,payload),"PKCS1 corrupted padding rejected");
        auto emBad2=em; emBad2[255]^=0x01;
        CHECK(!verifyPkcs1Sha256(emBad2,payload),"PKCS1 corrupted hash rejected");
    }
    double t0=1700000000.0;
    CHECK(trialDaysLeft(t0,t0)==14,"trial day 0 = 14 left");
    CHECK(trialDaysLeft(t0,t0+13.5*86400)==1,"trial day 13.5 = 1 left");
    CHECK(trialDaysLeft(t0,t0+14*86400)==0,"trial day 14 = 0 left");
    CHECK(trialDaysLeft(t0,t0+100*86400)==0,"trial long expired = 0");
    CHECK(trialDaysLeft(0,t0)==14,"no first-run = full trial");
    CHECK(activationCountAllowed(3),"3 activations allowed");
    CHECK(!activationCountAllowed(4),"4 activations refused");
    std::printf("\n%d/%d tests passed\n", total-failed, total);
    return failed?1:0;
}
