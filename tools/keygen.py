#!/usr/bin/env python3
"""MeloWave Pump - générateur de clés de licence signées RSA (vente Payhip).

Format de clé : MWP1.<payload base64url>.<signature base64url>
  payload  : "PUMP|<serial>|<YYYYMMDD>|3" (le 4e champ = activations max ;
             un 5e champ e-mail optionnel peut suivre, vide pour le pool)
  signature: RSA PKCS#1 v1.5 SHA-256 du payload (clé privée RSA-2048)

Usage :
    python3 tools/keygen.py            # génère/réutilise la paire de clés,
                                       # écrit l'en-tête public, le pool de
                                       # 500 clés et la clé de test
    python3 tools/keygen.py 1000       # pool de 1000 clés

Sorties :
    tools/keys/private.pem   CLÉ PRIVÉE - ne jamais committer ni partager
    tools/keys/pool.csv      clés à importer dans Payhip (une par ligne)
    tools/keys/test-key.txt  clé de test pour Nathan
    Source/LicensePublicKey.h  clé publique embarquée dans le plugin

La paire de clés n'est générée qu'une fois : si tools/keys/private.pem
existe déjà, elle est réutilisée (les clés déjà vendues restent valides).
Dépendances : openssl en ligne de commande uniquement.
"""
import base64
import datetime
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
KEYS_DIR = os.path.join(ROOT, "tools", "keys")
PRIVATE_PEM = os.path.join(KEYS_DIR, "private.pem")
POOL_CSV = os.path.join(KEYS_DIR, "pool.csv")
TEST_KEY = os.path.join(KEYS_DIR, "test-key.txt")
PUBLIC_HEADER = os.path.join(ROOT, "Source", "LicensePublicKey.h")


def run(cmd, **kw):
    return subprocess.run(cmd, check=True, capture_output=True, **kw)


def b64url(data: bytes) -> str:
    return base64.urlsafe_b64encode(data).decode().rstrip("=")


def ensure_keypair() -> bool:
    """Returns True if a fresh keypair was generated."""
    os.makedirs(KEYS_DIR, exist_ok=True)
    if os.path.exists(PRIVATE_PEM):
        return False
    run(["openssl", "genpkey", "-algorithm", "RSA",
         "-pkeyopt", "rsa_keygen_bits:2048", "-out", PRIVATE_PEM])
    os.chmod(PRIVATE_PEM, 0o600)
    return True


def public_numbers():
    """Returns (exponent_hex, modulus_hex) lowercase, no leading zeros."""
    mod = run(["openssl", "rsa", "-in", PRIVATE_PEM, "-modulus", "-noout"],
              text=True).stdout.strip()
    modulus_hex = mod.split("=", 1)[1].strip().lstrip("0").lower() or "0"
    text = run(["openssl", "rsa", "-in", PRIVATE_PEM, "-text", "-noout"],
               text=True).stdout
    m = re.search(r"publicExponent:\s*\d+\s*\(0x([0-9a-fA-F]+)\)", text)
    if not m:
        m = re.search(r"Exponent:\s*\d+\s*\(0x([0-9a-fA-F]+)\)", text)
    exponent_hex = m.group(1).lstrip("0").lower() or "0"
    return exponent_hex, modulus_hex


def write_public_header(exponent_hex, modulus_hex):
    key_string = f"{exponent_hex},{modulus_hex}"
    content = f"""// MeloWave Pump - clé publique RSA de vérification des licences.
// Généré par tools/keygen.py. La clé privée correspondante reste chez
// MeloWave Studio (tools/keys/private.pem, jamais publiée).
// Format juce::RSAKey : "exposant_hex,modulus_hex".
#pragma once
namespace mwpump::licenseconfig {{
inline constexpr const char* RSA_PUBLIC_KEY =
    "{key_string}";
}} // namespace mwpump::licenseconfig
"""
    with open(PUBLIC_HEADER, "w") as f:
        f.write(content)


def sign_payload(payload: str) -> str:
    sig = run(["openssl", "dgst", "-sha256", "-sign", PRIVATE_PEM],
              input=payload.encode()).stdout
    return f"MWP1.{b64url(payload.encode())}.{b64url(sig)}"


def main() -> None:
    pool_size = int(sys.argv[1]) if len(sys.argv) > 1 else 500
    fresh = ensure_keypair()
    exponent_hex, modulus_hex = public_numbers()
    write_public_header(exponent_hex, modulus_hex)

    today = datetime.date.today().strftime("%Y%m%d")
    keys = []
    for i in range(1, pool_size + 1):
        payload = f"PUMP|MWP-{i:06d}|{today}|3"
        keys.append(sign_payload(payload))
    with open(POOL_CSV, "w") as f:
        f.write("\n".join(keys) + "\n")

    test_key = sign_payload(f"PUMP|NATHAN-TEST|{today}|3")
    with open(TEST_KEY, "w") as f:
        f.write(test_key + "\n")

    print(f"Paire RSA-2048 : {'générée' if fresh else 'réutilisée'} ({PRIVATE_PEM})")
    print(f"Clé publique écrite : {PUBLIC_HEADER}")
    print(f"Pool Payhip : {len(keys)} clés -> {POOL_CSV}")
    print(f"Clé de test : {TEST_KEY}")
    print("RAPPEL : tools/keys/private.pem ne doit jamais être committée ni partagée.")


if __name__ == "__main__":
    main()
