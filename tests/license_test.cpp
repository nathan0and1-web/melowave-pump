// MeloWave Pump - RSA licence verification tests (JUCE console app)
//
// Mode 1 (default, self-contained): generates a throwaway 1024-bit RSA
// keypair with juce::RSAKey, signs a payload the same way tools/keygen.py
// does (PKCS#1 v1.5 SHA-256), and checks the production verification
// path accepts it and rejects tampered variants. No secrets in the repo.
//
// Mode 2 (cross-test with the real keygen): pass the path of a key file
// (e.g. tools/keys/test-key.txt); the key is verified against the
// production public key embedded in the plugin, and tampered variants
// of it must be rejected. This proves Python keygen -> C++ verifier
// compatibility end to end.
#include <JuceHeader.h>
#include "LicenseLogic.h"
#include "LicenseVerify.h"
#include <cstdio>

using namespace mwpump;

static int total = 0, failed = 0;
#define CHECK(cond,msg) do{ total++; if(!(cond)){ failed++; std::printf("FAIL %s (line %d)\n",msg,__LINE__);} else std::printf("ok   %s\n",msg);}while(0)

static juce::String signPayload (const std::string& payload, const juce::RSAKey& priv, size_t modulusBytes)
{
    auto em = licenselogic::buildPkcs1Sha256Block (payload, modulusBytes);
    juce::BigInteger m;
    m.parseString (juce::String (licenselogic::bytesToHex (em)), 16);
    if (! priv.applyToValue (m))
        return {};
    juce::String hex = m.toString (16);
    while ((size_t) hex.length() < modulusBytes * 2)
        hex = "0" + hex;
    std::vector<uint8_t> sig;
    licenselogic::hexToBytes (hex.toStdString(), sig);
    return "MWP1." + juce::String (licenselogic::base64UrlEncode (payload))
         + "." + juce::String (licenselogic::base64UrlEncode (sig));
}

static juce::String tamperPayload (const juce::String& key)
{
    auto parsed = licenselogic::parseLicenseKey (key.toStdString());
    std::string p = parsed.payload;
    auto pos = p.find ("MWP-");
    if (pos != std::string::npos)
        p[pos + 4] = (p[pos + 4] == '0' ? '1' : '0');
    else if (! p.empty())
        p[5] = (p[5] == 'A' ? 'B' : 'A');
    return "MWP1." + juce::String (licenselogic::base64UrlEncode (p))
         + "." + juce::String (licenselogic::base64UrlEncode (parsed.signature));
}

static juce::String tamperSignature (const juce::String& key)
{
    auto parsed = licenselogic::parseLicenseKey (key.toStdString());
    auto sig = parsed.signature;
    if (! sig.empty())
        sig[sig.size() / 2] ^= 0x01;
    return "MWP1." + juce::String (licenselogic::base64UrlEncode (parsed.payload))
         + "." + juce::String (licenselogic::base64UrlEncode (sig));
}

int main (int argc, char** argv)
{
    if (argc > 1)
    {
        // Cross-test against the production keypair via tools/keygen.py.
        juce::File f { juce::String (argv[1]) };
        if (! f.existsAsFile())
        {
            std::printf ("FAIL key file not found: %s\n", argv[1]);
            return 1;
        }
        juce::String key = f.loadFileAsString().trim();
        licenselogic::ParsedKey parsed;
        juce::String reason;
        bool ok = licenseverify::verifyLicenseKey (key, &parsed, &reason);
        CHECK (ok, "keygen key accepted by production verifier");
        if (! ok)
            std::printf ("     reason: %s\n", reason.toRawUTF8());
        CHECK (parsed.product == "PUMP", "keygen key product = PUMP");
        CHECK (! licenseverify::verifyLicenseKey (tamperPayload (key)), "keygen key, tampered payload rejected");
        CHECK (! licenseverify::verifyLicenseKey (tamperSignature (key)), "keygen key, tampered signature rejected");
        std::printf ("\n%d/%d licence cross-tests passed\n", total - failed, total);
        return failed ? 1 : 0;
    }

    // Self-contained roundtrip with a throwaway keypair.
    juce::RSAKey pub, priv;
    const int seeds[] = { 12345, 67890, 424242, 20261210 };
    juce::RSAKey::createKeyPair (pub, priv, 1024, seeds, 4);
    CHECK (pub.isValid() && priv.isValid(), "throwaway RSA keypair generated");
    const juce::String pubString = pub.toString();
    const size_t modulusBytes = (size_t) pubString.fromFirstOccurrenceOf (",", false, false).length() / 2;

    const std::string payload = "PUMP|MWP-000042|20261210|3";
    juce::String key = signPayload (payload, priv, modulusBytes);
    CHECK (key.startsWith ("MWP1."), "signed key has MWP1. prefix");

    licenselogic::ParsedKey parsed;
    juce::String reason;
    bool ok = licenseverify::verifyLicenseKey (key, pubString, &parsed, &reason);
    CHECK (ok, "valid signed key accepted");
    if (! ok)
        std::printf ("     reason: %s\n", reason.toRawUTF8());
    CHECK (parsed.serial == "MWP-000042" && parsed.activations == 3, "payload fields parsed");

    CHECK (! licenseverify::verifyLicenseKey (tamperPayload (key), pubString), "tampered payload rejected");
    CHECK (! licenseverify::verifyLicenseKey (tamperSignature (key), pubString), "tampered signature rejected");

    juce::String wrongProduct = signPayload ("TUNE|MWP-000042|20261210|3", priv, modulusBytes);
    juce::String wrongReason;
    CHECK (! licenseverify::verifyLicenseKey (wrongProduct, pubString, nullptr, &wrongReason)
           && wrongReason == "product", "other-product key rejected as product mismatch");

    juce::String withEmail = signPayload ("PUMP|MWP-000043|20261210|3|acheteur@exemple.fr", priv, modulusBytes);
    CHECK (licenseverify::verifyLicenseKey (withEmail, pubString), "key with buyer e-mail field accepted");

    CHECK (! licenseverify::verifyLicenseKey ("", pubString), "empty key rejected");
    CHECK (! licenseverify::verifyLicenseKey ("MWP1-AAAA-BBBB-CCCC-DDDD", pubString), "old checksum format rejected");
    CHECK (! licenseverify::verifyLicenseKey ("nimporte quoi", pubString), "garbage rejected");

    // A key signed by another keypair must not verify.
    juce::RSAKey pub2, priv2;
    const int seeds2[] = { 999, 31337, 271828, 141421 };
    juce::RSAKey::createKeyPair (pub2, priv2, 1024, seeds2, 4);
    juce::String foreign = signPayload (payload, priv2, modulusBytes);
    CHECK (! licenseverify::verifyLicenseKey (foreign, pubString), "key from another keypair rejected");

    std::printf ("\n%d/%d licence tests passed\n", total - failed, total);
    return failed ? 1 : 0;
}
