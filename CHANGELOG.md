# Changelog — MeloWave Pump

## v1.0.1 — 2026-12-10

- Clés de licence courtes Ed25519 (format MWP2, 96 caractères) compatibles avec la limite de 100 caractères des clés importées dans Payhip ; pool de 10 000 clés. Les clés RSA MWP1 de la v1.0.0 (383 caractères) n'ont jamais été vendues.
- Lien d'achat réel branché dans le plugin : https://payhip.com/b/kOoXF.
- Vérification de licence toujours 100 % hors-ligne, sans dépendance externe.
- Correctif de portabilité MSVC : l'arithmétique Ed25519 n'utilise plus le type 128 bits spécifique à GCC/Clang (multiplication 64×64→128 portable en moitiés 32 bits), ce qui débloque la compilation Windows ; résultats bit-exacts, clés inchangées.
- Correction de l'encodage des textes français : les libellés accentués de l'interface et des paramètres (« Réduction », « Décalage », « Médiums », placeholder de la clé…) s'affichaient en mojibake (« RÃ©duction ») car ils transitaient par des littéraux char* convertis implicitement en juce::String (ASCII uniquement). Ils sont maintenant décodés explicitement en UTF-8 (String::fromUTF8) et la compilation MSVC utilise /utf-8.

## v1.0.0 — 2026-12-10

Première version.

- Moteur de ducking synchronisé au tempo, code original, latence zéro.
- 12 formes de courbe + Custom 8 points éditable à la souris.
- Modes Sync (PPQ hôte), Sidechain (détecteur crête + seuil) et MIDI (note-on).
- Multibande 3 bandes optionnel (200 Hz / 3 kHz), quantités par bande.
- Rythmes 1/1…1/16 + triolets, Curve ±100, Shift ±25 %, lissage anti-clics.
- 8 presets intégrés, tous paramètres automatisables.
- Essai 14 jours toutes fonctions, clés de licence signées RSA vérifiées hors-ligne (vente Payhip/PayPal, 3 activations par clé).
- Formats VST3 (Windows/macOS/Linux), AU (macOS), Standalone.
