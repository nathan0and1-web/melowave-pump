#pragma once
// Pure licence logic (no JUCE, no network) - shared by LicenseManager,
// LicenseVerify and the standalone tests.
//
// Licence keys are RSA-signed (PKCS#1 v1.5, SHA-256) and sold through
// Payhip: tools/keygen.py generates a pool of keys, Payhip delivers one
// per purchase. Key format:
//   MWP1.<payload base64url>.<signature base64url>
//   payload = "PUMP|<serial>|<YYYYMMDD>|<activations>[|<email>]"
// The plugin embeds only the RSA public key (LicensePublicKey.h) and
// verifies signatures fully offline.
#include <string>
#include <vector>
#include <cstdint>
#include <algorithm>
#include <cmath>
#include "LicenseConfig.h"
#include "Sha256.h"

namespace mwpump::licenselogic {

// ---------- small helpers ----------
inline std::string trim(const std::string& s){
    size_t a=s.find_first_not_of(" \t\r\n"); if(a==std::string::npos) return "";
    size_t b=s.find_last_not_of(" \t\r\n"); return s.substr(a,b-a+1);
}
inline std::vector<std::string> split(const std::string& s,char sep){
    std::vector<std::string> out; size_t start=0;
    for(size_t i=0;i<=s.size();i++) if(i==s.size()||s[i]==sep){ out.push_back(s.substr(start,i-start)); start=i+1; }
    return out;
}
inline std::string bytesToHex(const std::vector<uint8_t>& b){
    static const char* h="0123456789abcdef"; std::string o; o.reserve(b.size()*2);
    for(uint8_t v:b){ o+=h[v>>4]; o+=h[v&15]; } return o;
}
inline bool hexToBytes(const std::string& hex,std::vector<uint8_t>& out){
    out.clear(); if(hex.size()%2) return false;
    auto val=[](char c)->int{ if(c>='0'&&c<='9')return c-'0'; if(c>='a'&&c<='f')return c-'a'+10; if(c>='A'&&c<='F')return c-'A'+10; return -1; };
    for(size_t i=0;i<hex.size();i+=2){ int hi=val(hex[i]),lo=val(hex[i+1]); if(hi<0||lo<0) return false; out.push_back((uint8_t)((hi<<4)|lo)); }
    return true;
}
inline std::vector<uint8_t> sha256Bytes(const std::string& input){
    std::string hex=Sha256::hashHex(input); std::vector<uint8_t> out; hexToBytes(hex,out); return out;
}

// ---------- base64url ----------
inline bool base64UrlDecode(const std::string& in,std::vector<uint8_t>& out){
    out.clear();
    auto val=[](char c)->int{
        if(c>='A'&&c<='Z')return c-'A'; if(c>='a'&&c<='z')return c-'a'+26;
        if(c>='0'&&c<='9')return c-'0'+52; if(c=='-')return 62; if(c=='_')return 63; return -1; };
    int acc=0, bits=0;
    for(char c:in){
        if(c=='=') break;
        int v=val(c); if(v<0) return false;
        acc=(acc<<6)|v; bits+=6;
        if(bits>=8){ bits-=8; out.push_back((uint8_t)((acc>>bits)&0xff)); }
    }
    return true;
}
inline std::string base64UrlEncode(const std::vector<uint8_t>& data){
    static const char* t="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
    std::string o; int acc=0,bits=0;
    for(uint8_t b:data){ acc=(acc<<8)|b; bits+=8; while(bits>=6){ bits-=6; o+=t[(acc>>bits)&63]; } }
    if(bits>0) o+=t[(acc<<(6-bits))&63];
    return o;
}
inline std::string base64UrlEncode(const std::string& s){
    return base64UrlEncode(std::vector<uint8_t>(s.begin(),s.end()));
}

// ---------- key parsing ----------
struct ParsedKey {
    bool ok=false;
    std::string error;            // machine-readable reason when !ok
    std::string payload;          // decoded payload text
    std::vector<uint8_t> signature;
    std::string product, serial, date, email;
    int activations=0;
};
inline ParsedKey parseLicenseKey(const std::string& keyIn){
    ParsedKey r;
    std::string key=trim(keyIn);
    auto parts=split(key,'.');
    if(parts.size()!=3||parts[0]!="MWP1"){ r.error="format"; return r; }
    std::vector<uint8_t> payloadBytes;
    if(!base64UrlDecode(parts[1],payloadBytes)||payloadBytes.empty()){ r.error="payload"; return r; }
    for(uint8_t b:payloadBytes) if(b<0x20||b>0x7e){ r.error="payload"; return r; }
    r.payload.assign(payloadBytes.begin(),payloadBytes.end());
    if(!base64UrlDecode(parts[2],r.signature)||r.signature.size()<64||r.signature.size()>1024){ r.error="signature"; return r; }
    auto f=split(r.payload,'|');
    if(f.size()<4){ r.error="fields"; return r; }
    r.product=f[0]; r.serial=f[1]; r.date=f[2];
    if(r.serial.empty()){ r.error="fields"; return r; }
    if(r.date.size()!=8||r.date.find_first_not_of("0123456789")!=std::string::npos){ r.error="fields"; return r; }
    try{ r.activations=std::stoi(f[3]); }catch(...){ r.error="fields"; return r; }
    if(r.activations<1||r.activations>99){ r.error="fields"; return r; }
    if(f.size()>4) r.email=f[4];
    if(r.product!=licenseconfig::PRODUCT_CODE){ r.error="product"; return r; }
    r.ok=true; return r;
}

// ---------- PKCS#1 v1.5 SHA-256 ----------
inline const std::vector<uint8_t>& digestInfoSha256Prefix(){
    static const std::vector<uint8_t> p={0x30,0x31,0x30,0x0d,0x06,0x09,0x60,0x86,0x48,0x01,0x65,0x03,0x04,0x02,0x01,0x05,0x00,0x04,0x20};
    return p;
}
// Builds the encoded message EM = 00 01 FF..FF 00 || DigestInfo || H(payload)
inline std::vector<uint8_t> buildPkcs1Sha256Block(const std::string& payload,size_t emSize){
    auto hash=sha256Bytes(payload);
    const auto& prefix=digestInfoSha256Prefix();
    size_t tail=prefix.size()+hash.size();
    std::vector<uint8_t> em;
    if(emSize<tail+11) return em;
    em.push_back(0x00); em.push_back(0x01);
    for(size_t i=0;i<emSize-tail-3;i++) em.push_back(0xff);
    em.push_back(0x00);
    em.insert(em.end(),prefix.begin(),prefix.end());
    em.insert(em.end(),hash.begin(),hash.end());
    return em;
}
// Verifies a recovered EM (after the RSA public operation) against payload.
inline bool verifyPkcs1Sha256(const std::vector<uint8_t>& em,const std::string& payload){
    const auto& prefix=digestInfoSha256Prefix();
    size_t tail=prefix.size()+32;
    if(em.size()<tail+11) return false;
    if(em[0]!=0x00||em[1]!=0x01) return false;
    size_t i=2; while(i<em.size()&&em[i]==0xff) i++;
    if(i<2+8) return false;                    // at least 8 FF bytes
    if(i>=em.size()||em[i]!=0x00) return false;
    i++;
    if(em.size()-i!=tail) return false;
    for(size_t j=0;j<prefix.size();j++) if(em[i+j]!=prefix[j]) return false;
    auto hash=sha256Bytes(payload);
    for(size_t j=0;j<32;j++) if(em[i+prefix.size()+j]!=hash[j]) return false;
    return true;
}

// ---------- trial / activation helpers ----------
inline int trialDaysLeft(double firstRunEpoch,double nowEpoch,int trialDays=licenseconfig::TRIAL_DAYS){
    if(firstRunEpoch<=0) return trialDays;
    double elapsed=(nowEpoch-firstRunEpoch)/86400.0;
    return std::max(0, trialDays-(int)std::floor(elapsed));
}
inline bool activationCountAllowed(int uses,int maxAct=licenseconfig::MAX_ACTIVATIONS){ return uses<=maxAct; }

} // namespace mwpump::licenselogic
