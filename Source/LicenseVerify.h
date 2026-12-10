#pragma once
// RSA signature verification for MWP1 licence keys (JUCE side).
// Uses juce::RSAKey for the public operation, then the pure PKCS#1 v1.5
// SHA-256 check from LicenseLogic.h. Shared by LicenseManager and the
// license_test console app.
#include <juce_cryptography/juce_cryptography.h>
#include "LicenseLogic.h"
#include "LicensePublicKey.h"

namespace mwpump::licenseverify {

// Applies the RSA public operation to the signature and checks the
// recovered PKCS#1 v1.5 block against the payload hash.
// publicKeyString uses the juce::RSAKey format "exponent_hex,modulus_hex".
inline bool verifySignature(const licenselogic::ParsedKey& parsed,
                            const juce::String& publicKeyString)
{
    juce::RSAKey pub(publicKeyString);
    if (!pub.isValid())
        return false;

    const auto modulusHex = publicKeyString.fromFirstOccurrenceOf(",", false, false);
    const size_t modulusBytes = (size_t) modulusHex.length() / 2;
    if (parsed.signature.size() != modulusBytes)
        return false;

    juce::BigInteger value;
    value.parseString(juce::String(licenselogic::bytesToHex(parsed.signature)), 16);
    if (value <= 0)
        return false;
    if (!pub.applyToValue(value))
        return false;

    juce::String hex = value.toString(16);
    while ((size_t) hex.length() < modulusBytes * 2)
        hex = "0" + hex;
    if ((size_t) hex.length() != modulusBytes * 2)
        return false;

    std::vector<uint8_t> em;
    if (!licenselogic::hexToBytes(hex.toStdString(), em))
        return false;
    return licenselogic::verifyPkcs1Sha256(em, parsed.payload);
}

// Full check: parse + product + RSA signature.
// On failure, errorOut (if given) receives a machine-readable reason
// ("format", "payload", "signature", "fields", "product", "rsa").
inline bool verifyLicenseKey(const juce::String& key,
                             const juce::String& publicKeyString,
                             licenselogic::ParsedKey* parsedOut = nullptr,
                             juce::String* errorOut = nullptr)
{
    auto parsed = licenselogic::parseLicenseKey(key.toStdString());
    if (parsedOut != nullptr)
        *parsedOut = parsed;
    if (!parsed.ok)
    {
        if (errorOut != nullptr)
            *errorOut = parsed.error;
        return false;
    }
    if (!verifySignature(parsed, publicKeyString))
    {
        if (errorOut != nullptr)
            *errorOut = "rsa";
        return false;
    }
    return true;
}

// Production-key convenience wrapper.
inline bool verifyLicenseKey(const juce::String& key,
                             licenselogic::ParsedKey* parsedOut = nullptr,
                             juce::String* errorOut = nullptr)
{
    return verifyLicenseKey(key, juce::String(licenseconfig::RSA_PUBLIC_KEY), parsedOut, errorOut);
}

} // namespace mwpump::licenseverify
