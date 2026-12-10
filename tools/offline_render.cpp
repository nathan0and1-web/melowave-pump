// MeloWave Pump - offline demo renderer (no JUCE, no external deps)
// 2 bars dry then 2 bars pumped, 128 BPM, kick on every beat + pad chord.
#include "PumpEngine.h"
#include <cstdio>
#include <cstdint>
#include <cmath>
#include <vector>
#include <string>
using namespace melowave;

static void writeWav(const std::string& path,const std::vector<float>& L,const std::vector<float>& R,int sr){
    FILE* f=std::fopen(path.c_str(),"wb"); if(!f){ std::printf("cannot open %s\n",path.c_str()); return; }
    uint32_t n=(uint32_t)L.size(), dataBytes=n*4;
    auto w32=[&](uint32_t v){ std::fwrite(&v,4,1,f); }; auto w16=[&](uint16_t v){ std::fwrite(&v,2,1,f); };
    std::fwrite("RIFF",1,4,f); w32(36+dataBytes); std::fwrite("WAVEfmt ",1,8,f); w32(16); w16(1); w16(2);
    w32((uint32_t)sr); w32((uint32_t)sr*4); w16(4); w16(16); std::fwrite("data",1,4,f); w32(dataBytes);
    for(uint32_t i=0;i<n;i++){ for(float s:{L[i],R[i]}){ int16_t v=(int16_t)std::max(-32767.f,std::min(32767.f,s*30000.f)); std::fwrite(&v,2,1,f);} }
    std::fclose(f);
}
static float kickSample(double t){ // t seconds since kick start
    if(t<0||t>0.35) return 0;
    double f=120.0*std::exp(-t*30.0)+42.0;
    double env=std::exp(-t*12.0);
    return (float)(std::sin(2*3.141592653589793*f*t)*env*0.9);
}
int main(int argc,char** argv){
    std::string out = argc>1?argv[1]:"demo/melowave-pump-demo.wav";
    const int sr=44100; const double bpm=128.0;
    const double beat=60.0/bpm; const int bars=4; const int total=(int)(beat*4*bars*sr);
    std::vector<float> dryL(total),dryR(total),outL(total),outR(total);
    // pad: Am chord A2 C3 E3 A3 with slow tremolo, detuned saws softened
    const float freqs[]={110.f,130.81f,164.81f,220.f};
    PumpEngine eng; eng.prepare(sr);
    PumpParams p; p.mix=0.85f; p.shape=0; p.rateBeats=1.f; p.mode=0; p.bpm=(float)bpm; p.smooth01=0.15f;
    eng.setParams(p);
    double padGainDryBeats=0,padGainPumpBeats=0; int beatCountDry=0,beatCountPump=0;
    for(int i=0;i<total;i++){
        double t=i/(double)sr;
        float pad=0; for(float fr:freqs){ pad+= (float)(std::sin(2*3.141592653589793*fr*t)*0.6 + std::sin(2*3.141592653589793*fr*1.005*t)*0.3); }
        pad*=0.11f*(0.85f+0.15f*std::sin(2*3.141592653589793*0.25*t));
        double beatPos=t/beat; double sinceKick=(beatPos-std::floor(beatPos))*beat;
        float kick=kickSample(sinceKick);
        float dryLch=pad+kick, dryRch=pad*0.95f+kick;
        dryL[i]=dryLch; dryR[i]=dryRch;
        bool pumped = t >= beat*8; // bars 3-4
        float oL,oR;
        if(pumped){ eng.processSample(pad,pad*0.95f,0,0,oL,oR); outL[i]=oL+kick; outR[i]=oR+kick; }
        else { // keep engine phase aligned during dry bars
            eng.processSample(pad,pad*0.95f,0,0,oL,oR); outL[i]=dryLch; outR[i]=dryRch; }
        // measure pad gain near beat starts (first 60ms of each beat)
        if(sinceKick<0.06){ if(pumped){ padGainPumpBeats+=eng.getCurrentGain(); beatCountPump++; } else { padGainDryBeats+=1.0; beatCountDry++; } }
    }
    writeWav(out,outL,outR,sr);
    std::string dryPath=out; auto pos=dryPath.rfind(".wav"); if(pos!=std::string::npos) dryPath=dryPath.substr(0,pos)+"-dry.wav";
    writeWav(dryPath,dryL,dryR,sr);
    double dryAvg=beatCountDry?padGainDryBeats/beatCountDry:1.0;
    double pumpAvg=beatCountPump?padGainPumpBeats/beatCountPump:1.0;
    std::printf("Demo: %s (%.2f s, %d Hz stereo 16-bit)\n",out.c_str(),total/(double)sr,sr);
    std::printf("Dry reference: %s\n",dryPath.c_str());
    std::printf("Gain moyen du pad sur les temps forts : dry %.3f -> pompe %.3f (reduction %.1f dB)\n",dryAvg,pumpAvg,20*std::log10(std::max(0.001,pumpAvg/dryAvg)));
    return 0;
}
