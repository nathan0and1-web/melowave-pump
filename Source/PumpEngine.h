#pragma once
// MeloWave Pump - original sidechain/ducking engine (header-only, no JUCE).
// Copyright (c) 2026 MeloWave Studio. MIT licence (see LICENSE).
#include <cmath>
#include <algorithm>
#include <array>
#include <cstddef>

namespace melowave {

struct Biquad {
    double b0=1,b1=0,b2=0,a1=0,a2=0, x1=0,x2=0,y1=0,y2=0;
    void reset(){x1=x2=y1=y2=0;}
    void setLowpass(double sr,double f,double q=0.7071067811865476){
        double w=2*3.141592653589793*f/sr, cw=std::cos(w), sw=std::sin(w), al=sw/(2*q);
        double a0=1+al; b0=((1-cw)/2)/a0; b1=(1-cw)/a0; b2=b0; a1=(-2*cw)/a0; a2=(1-al)/a0;
    }
    void setHighpass(double sr,double f,double q=0.7071067811865476){
        double w=2*3.141592653589793*f/sr, cw=std::cos(w), sw=std::sin(w), al=sw/(2*q);
        double a0=1+al; b0=((1+cw)/2)/a0; b1=-(1+cw)/a0; b2=b0; a1=(-2*cw)/a0; a2=(1-al)/a0;
    }
    float process(float x){
        double y=b0*x+b1*x1+b2*x2-a1*y1-a2*y2;
        x2=x1;x1=x;y2=y1;y1=y; return (float)y;
    }
};

struct PumpParams {
    float mix=0.8f; int shape=0; float curve=0.f; float rateBeats=1.f; int mode=0; //0 Sync 1 SC 2 MIDI
    float smooth01=0.2f; float shiftPct=0.f; float thresholdDb=-24.f;
    bool multiband=false; float lowAmt=1.f, midAmt=1.f, highAmt=1.f;
    std::array<float,8> custom{{0.f,0.06f,0.18f,0.35f,0.55f,0.74f,0.9f,1.f}};
    float bpm=128.f;
};

class PumpEngine {
public:
    static constexpr int kNumShapes=13;
    static constexpr int kNumRates=7;
    static float rateBeatsForIndex(int i){
        static const float r[kNumRates]={4.f,2.f,1.f,0.5f,0.25f,2.f/3.f,1.f/3.f};
        return r[std::clamp(i,0,kNumRates-1)];
    }
    static const char* shapeName(int i){
        static const char* n[kNumShapes]={"Classic Pump","Tight","Smooth","Punchy","Long Tail","Bounce","Gate","Exponential","Deep House","Hard EDM","Trance Gate","Offbeat","Custom"};
        return n[std::clamp(i,0,kNumShapes-1)];
    }
    static const char* rateName(int i){
        static const char* n[kNumRates]={"1/1","1/2","1/4","1/8","1/16","1/4T","1/8T"};
        return n[std::clamp(i,0,kNumRates-1)];
    }
    static float smoothstep(float t){ t=std::clamp(t,0.f,1.f); return t*t*(3.f-2.f*t); }

    static float customGainAt(float t, const std::array<float,8>& p){
        t=std::clamp(t,0.f,1.f);
        float pos=t*7.f; int i=std::min(6,(int)std::floor(pos)); float f=pos-(float)i;
        float mu=(1.f-std::cos(f*3.141592653589793f))*0.5f;
        return std::clamp(p[i]*(1.f-mu)+p[i+1]*mu,0.f,1.f);
    }
    // Raw shape gain g(t) in [0,1.1], t in [0,1]
    static float shapeGain(int shape, float t, const std::array<float,8>& custom){
        t=std::clamp(t,0.f,1.f);
        float g=1.f;
        switch(shape){
            case 0: g=std::pow(t,1.5f); break; // Classic Pump
            case 1: g=1.f-std::pow(1.f-t,3.f); break; // Tight (fast recovery)
            case 2: g=smoothstep(t); break; // Smooth
            case 3: g=(t<0.12f)? t/0.12f*0.05f : 0.05f+0.95f*std::pow((t-0.12f)/0.88f,1.2f); break; // Punchy
            case 4: g=1.f-std::pow(1.f-t,1.4f); g=std::pow(g,0.8f); break; // Long Tail
            case 5: { // Bounce: overshoot near 0.75, back to 1 at 1
                float base=1.f-std::pow(1.f-t,2.2f);
                float bump=0.17f*std::exp(-std::pow((t-0.72f)/0.13f,2.f));
                g=base+bump*std::sin(3.141592653589793f*std::min(1.f,t*1.15f));
                if(t>0.92f) g=1.f+(g-1.f)*(1.f-t)/0.08f;
                break; }
            case 6: g=(t<0.5f)?0.f:smoothstep((t-0.5f)*8.f); break; // Gate
            case 7: g=(1.f-std::exp(-3.5f*t))/(1.f-std::exp(-3.5f)); break; // Exponential
            case 8: g=smoothstep(std::pow(t,1.25f)); break; // Deep House
            case 9: g=(t<0.4f)?0.f:std::pow((t-0.4f)/0.6f,0.8f); break; // Hard EDM
            case 10: { float f=std::fmod(t*4.f,1.f); g=(f<0.45f)?0.08f:0.08f+0.87f*smoothstep((f-0.45f)*4.f); break; } // Trance Gate
            case 11: g=1.f-0.92f*std::exp(-std::pow((t-0.5f)/0.16f,2.f)); break; // Offbeat dip
            case 12: g=customGainAt(t,custom); break;
            default: g=std::pow(t,1.5f); break;
        }
        if(!std::isfinite(g)) g=1.f;
        return std::clamp(g,0.f,1.1f);
    }
    static float applyCurve(float t,float curve){
        float ex=std::pow(4.f, std::clamp(curve,-100.f,100.f)/100.f); // 0.25..4
        return std::pow(std::clamp(t,0.f,1.f), ex);
    }
    // Full envelope gain (before mix) at phase t
    float envelopeGainAt(float t) const {
        float tw=applyCurve(t, params_.curve);
        return shapeGain(params_.shape, tw, params_.custom);
    }
    // Final broadband gain at phase t (with mix)
    float finalGainAt(float t) const {
        float g=envelopeGainAt(t);
        return std::clamp(1.f - params_.mix*(1.f-g), 0.f, 1.1f);
    }

    void prepare(double sampleRate){
        sr_=sampleRate>0?sampleRate:44100.0;
        setupCrossovers(); reset();
    }
    void reset(){
        phase_=0; oneShotPhase_=0; oneShotActive_=false; smoothedGain_=1.f;
        smoothedLow_=smoothedMid_=smoothedHigh_=1.f;
        detEnv_=0; detWasAbove_=false; refractory_=0; currentGain_=1.f;
        for(auto& b: lpLow_) b.reset(); for(auto& b: hpMid_) b.reset();
        for(auto& b: lpMid_) b.reset(); for(auto& b: hpHigh_) b.reset();
        for(auto& b: lpLowR_) b.reset(); for(auto& b: hpMidR_) b.reset();
        for(auto& b: lpMidR_) b.reset(); for(auto& b: hpHighR_) b.reset();
    }
    void setParams(const PumpParams& p){ params_=p; }
    const PumpParams& params() const { return params_; }
    void setHostInfo(double ppqBeats, double bpm, bool playing, bool hasPpq){
        if(bpm>20&&bpm<400) params_.bpm=(float)bpm;
        hostPlaying_=playing; hasPpq_=hasPpq;
        if(hasPpq && params_.mode==0){
            double cyc=ppqBeats / (double)std::max(0.01f,params_.rateBeats);
            phase_=cyc-std::floor(cyc);
        }
    }
    void retrigger(){
        oneShotPhase_=0; oneShotActive_=true;
        // Snap the smoothed gain to the envelope start so the duck bites
        // immediately on a trigger (smoothing then shapes the recovery).
        float g=envelopeGainAt(0.f);
        smoothedGain_=std::clamp(1.f-params_.mix*(1.f-g),0.f,1.1f);
        smoothedLow_=std::clamp(1.f-params_.mix*params_.lowAmt*(1.f-g),0.f,1.1f);
        smoothedMid_=std::clamp(1.f-params_.mix*params_.midAmt*(1.f-g),0.f,1.1f);
        smoothedHigh_=std::clamp(1.f-params_.mix*params_.highAmt*(1.f-g),0.f,1.1f);
    }
    float getPhase() const {
        if(params_.mode!=0) return (float)oneShotPhase_;
        double eff=phase_ + params_.shiftPct/100.0; eff-=std::floor(eff); return (float)eff;
    }
    float getCurrentGain() const { return currentGain_; }
    float getGainReductionDb() const { return currentGain_>0.001f? 20.f*std::log10(currentGain_) : -60.f; }
    double envelopeDurationSamples() const {
        return (double)params_.rateBeats * 60.0/(double)std::max(20.f,params_.bpm) * sr_;
    }
    bool detectorTriggered(float scSample){
        float a=std::fabs(scSample);
        float rel=(float)std::exp(-1.0/(0.05*sr_));
        detEnv_=std::max(a, detEnv_*rel);
        float thr=std::pow(10.f, params_.thresholdDb/20.f);
        bool above=detEnv_>thr;
        bool trig=false;
        if(above && !detWasAbove_ && refractory_<=0){ trig=true; refractory_=(int)std::min(0.05*sr_, envelopeDurationSamples()*0.5); }
        if(refractory_>0) refractory_--;
        detWasAbove_=above;
        return trig;
    }
    float smoothingCoeff() const {
        float ms=0.5f+std::clamp(params_.smooth01,0.f,1.f)*29.5f;
        return 1.f-(float)std::exp(-1.0/((double)ms/1000.0*sr_));
    }
    void processSample(float inL,float inR,float scL,float scR,float& outL,float& outR){
        if(!std::isfinite(inL)) inL=0; if(!std::isfinite(inR)) inR=0;
        // Trigger logic
        if(params_.mode==1){
            float sc=std::max(std::fabs(scL),std::fabs(scR));
            if(detectorTriggered(sc)) retrigger();
        }
        float g;
        if(params_.mode==0){
            double effPhase=phase_ + params_.shiftPct/100.0;
            effPhase-=std::floor(effPhase);
            g=envelopeGainAt((float)effPhase);
            bool advance = !hasPpq_ || hostPlaying_;
            if(advance){
                phase_ += (double)params_.bpm/60.0/sr_/(double)std::max(0.01f,params_.rateBeats);
                if(phase_>=1.0) phase_-=std::floor(phase_);
            }
        } else {
            if(oneShotActive_){
                g=envelopeGainAt((float)oneShotPhase_);
                oneShotPhase_ += 1.0/envelopeDurationSamples();
                if(oneShotPhase_>=1.0){ oneShotPhase_=1.0; oneShotActive_=false; }
            } else g=1.f;
        }
        float coeff=smoothingCoeff();
        if(!params_.multiband){
            float target=std::clamp(1.f-params_.mix*(1.f-g),0.f,1.1f);
            smoothedGain_ += coeff*(target-smoothedGain_);
            if(!std::isfinite(smoothedGain_)) smoothedGain_=1.f;
            smoothedGain_=std::clamp(smoothedGain_,0.f,1.1f);
            currentGain_=smoothedGain_;
            outL=inL*smoothedGain_; outR=inR*smoothedGain_;
        } else {
            float tL=std::clamp(1.f-params_.mix*params_.lowAmt*(1.f-g),0.f,1.1f);
            float tM=std::clamp(1.f-params_.mix*params_.midAmt*(1.f-g),0.f,1.1f);
            float tH=std::clamp(1.f-params_.mix*params_.highAmt*(1.f-g),0.f,1.1f);
            smoothedLow_+=coeff*(tL-smoothedLow_); smoothedMid_+=coeff*(tM-smoothedMid_); smoothedHigh_+=coeff*(tH-smoothedHigh_);
            smoothedLow_=std::clamp(smoothedLow_,0.f,1.1f); smoothedMid_=std::clamp(smoothedMid_,0.f,1.1f); smoothedHigh_=std::clamp(smoothedHigh_,0.f,1.1f);
            currentGain_=smoothedMid_;
            float lL=lpLow_[1].process(lpLow_[0].process(inL));
            float mL=lpMid_[1].process(lpMid_[0].process(hpMid_[1].process(hpMid_[0].process(inL))));
            float hL=hpHigh_[1].process(hpHigh_[0].process(inL));
            float lR=lpLowR_[1].process(lpLowR_[0].process(inR));
            float mR=lpMidR_[1].process(lpMidR_[0].process(hpMidR_[1].process(hpMidR_[0].process(inR))));
            float hR=hpHighR_[1].process(hpHighR_[0].process(inR));
            outL=lL*smoothedLow_+mL*smoothedMid_+hL*smoothedHigh_;
            outR=lR*smoothedLow_+mR*smoothedMid_+hR*smoothedHigh_;
        }
        if(!std::isfinite(outL)) outL=0; if(!std::isfinite(outR)) outR=0;
    }
    void processBlock(float* L,float* R,const float* scL,const float* scR,int num){
        for(int i=0;i<num;i++){ float oL,oR; processSample(L[i],R?R[i]:L[i], scL?scL[i]:0.f, scR?scR[i]:0.f,oL,oR); L[i]=oL; if(R)R[i]=oR; }
    }
    // Multiband split sum (gain 1) helper for tests
    float multibandSumSample(float x){
        float l=lpLow_[1].process(lpLow_[0].process(x));
        float m=lpMid_[1].process(lpMid_[0].process(hpMid_[1].process(hpMid_[0].process(x))));
        float h=hpHigh_[1].process(hpHigh_[0].process(x));
        return l+m+h;
    }
private:
    void setupCrossovers(){
        for(auto& b: lpLow_) b.setLowpass(sr_,200); for(auto& b: lpLowR_) b.setLowpass(sr_,200);
        for(auto& b: hpMid_) b.setHighpass(sr_,200); for(auto& b: hpMidR_) b.setHighpass(sr_,200);
        for(auto& b: lpMid_) b.setLowpass(sr_,3000); for(auto& b: lpMidR_) b.setLowpass(sr_,3000);
        for(auto& b: hpHigh_) b.setHighpass(sr_,3000); for(auto& b: hpHighR_) b.setHighpass(sr_,3000);
    }
    PumpParams params_; double sr_=44100;
    double phase_=0, oneShotPhase_=0; bool oneShotActive_=false;
    float smoothedGain_=1,smoothedLow_=1,smoothedMid_=1,smoothedHigh_=1,currentGain_=1;
    float detEnv_=0; bool detWasAbove_=false; int refractory_=0;
    bool hostPlaying_=false, hasPpq_=false;
    Biquad lpLow_[2],hpMid_[2],lpMid_[2],hpHigh_[2],lpLowR_[2],hpMidR_[2],lpMidR_[2],hpHighR_[2];
};
} // namespace melowave
