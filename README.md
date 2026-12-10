# MeloWave Pump — Sidechain & Ducking VST3

Effet de **ducking synchronisé au tempo** par MeloWave Studio : le volume d'une piste (pad, bass, synthé…) baisse brièvement à chaque temps pour laisser respirer le kick, puis remonte selon une courbe que tu dessines. Code 100 % original, latence zéro, pensé d'abord pour **FL Studio sous Windows**.

> Essai gratuit **14 jours, toutes fonctions**. Ensuite : 14 € sur Payhip, paiement PayPal (voir [Licence](#licence-essai-et-activation)).

## Fonctions

- **12 formes de courbe** : Classic Pump, Tight, Smooth, Punchy, Long Tail, Bounce, Gate, Exponential, Deep House, Hard EDM, Trance Gate, Offbeat + **Custom** (8 points déplaçables à la souris, clic sur la courbe pour basculer en Custom).
- **Courbe (Curve)** −100…+100 : déforme la remontée (plus lente ou plus rapide).
- **Rythmes** : 1/1, 1/2, 1/4, 1/8, 1/16, 1/4T, 1/8T (triolets inclus).
- **Décalage (Shift)** ±25 % du cycle, **Lissage** anti-clics, **Mix** 0–100 %.
- **Multibande 3 bandes** optionnel (crossovers ~200 Hz / ~3 kHz) : quantités de ducking séparées Graves / Médiums / Aigus — par exemple ne pomper que les graves.
- **3 modes de déclenchement** : Sync, Sidechain, MIDI (voir ci-dessous).
- **8 presets** : EDM Classic, House Groove, Techno Tight, Trance Pump, Deep & Smooth, Hardstyle Drive, Subtle Glue, Gate FX.
- Tous les paramètres sont **automatisables** dans ton DAW. Latence zéro (aucun lookahead).

## Les 3 modes

### Sync (défaut)
La courbe suit la position de lecture de ton DAW (PPQ + BPM). Aucun routage nécessaire : pose le plugin sur la piste à pomper, choisis 1/4, et ça pompe sur chaque temps. Si le DAW ne fournit pas de position, le plugin avance tout seul au BPM de l'hôte (128 par défaut).

### Sidechain
Le ducking se déclenche quand le signal d'entrée sidechain (typiquement ton kick) dépasse le **Seuil SC**. La durée de l'enveloppe = le rythme choisi. Idéal quand le kick n'est pas régulier (patterns, breaks).

**Routage sidechain dans FL Studio (21 et +) :**
1. Mets MeloWave Pump sur la piste à pomper (ex. le pad) dans le Mixer.
2. Sélectionne la piste du **kick** dans le Mixer.
3. En bas de la piste du pad, repère le bouton d'envoi (flèche) correspondant à la piste kick sélectionnée : **clic droit → « Sidechain to this track »** (envoi sidechain, le niveau audio envoyé reste à 0 — c'est normal, seul le signal de contrôle passe).
4. Ouvre MeloWave Pump, passe le **Mode** sur « Sidechain ».
5. Dans la fenêtre du plugin, onglet **Processing** (icône engrenage du wrapper FL) : vérifie que l'entrée sidechain est bien assignée à l'envoi créé à l'étape 3 (menu « Sidechain » du wrapper, FL Studio 21+ assigne souvent automatiquement le premier envoi sidechain).
6. Joue le morceau et règle le **Seuil SC** : baisse-le jusqu'à ce que chaque kick déclenche le pompage (la courbe s'anime), remonte-le si des sons parasites déclenchent.

> Astuce : en mode Sync tu n'as besoin d'aucun de ces routages. Le sidechain sert quand le kick ne tombe pas exactement sur la grille.

### MIDI
Chaque **note-on** MIDI reçue par le plugin relance l'enveloppe (durée = rythme choisi). Dans FL Studio : envoie des notes au plugin via un canal MIDI (MIDI Out vers le port du plugin, ou le piano roll de la piste du plugin selon ton routage). Pratique pour déclencher le pump depuis un pattern de notes fantômes calqué sur le kick.

## Installation Windows

1. Dézippe `MeloWavePump-Windows.zip`.
2. Lance **`install-windows.bat`** (il demande les droits administrateur) : le plugin est copié dans `C:\Program Files\Common Files\VST3`.
3. Dans FL Studio : **Options → Manage plugins → Find installed plugins**. Le plugin apparaît comme **MeloWave Pump** (MeloWave Studio), catégorie effets/dynamique.

Installation manuelle : copie le dossier `MeloWave Pump.vst3` dans `C:\Program Files\Common Files\VST3`, puis rescane comme ci-dessus.

macOS : copie le `.vst3` dans `/Library/Audio/Plug-Ins/VST3` (ou le `.component` AU dans `/Library/Audio/Plug-Ins/Components`), puis rescane dans ton DAW.
Linux : copie le `.vst3` dans `~/.vst3`.

## Licence, essai et activation

- **Essai gratuit 14 jours**, toutes fonctions, démarré au premier lancement. Aucune clé demandée pour essayer.
- Après l'essai, le plugin se charge toujours mais laisse passer l'audio **sans ducking** (aucune coupure de son), jusqu'à activation.
- **Achat : 14 €** sur Payhip (paiement PayPal ou carte) — clé de licence livrée automatiquement par e-mail, **3 activations** (machines) par clé, **remboursement 14 jours** sans question.
- Activation : colle ta clé (elle commence par `MWP2.`) dans le panneau licence en haut du plugin, bouton **Activer**. La vérification est **100 % hors-ligne** (signature Ed25519) : aucune connexion internet requise, jamais.
- Support : réponds à l'e-mail de confirmation d'achat Payhip.

## Dépannage

- **Le plugin n'apparaît pas après le scan** : vérifie que `MeloWave Pump.vst3` est bien dans `C:\Program Files\Common Files\VST3` (et pas dans un sous-dossier en trop), puis relance « Find installed plugins ». Dans FL Studio, coche « Verify plugins » si le scan semble sauter le fichier.
- **Le sidechain ne déclenche rien** : mode bien sur « Sidechain » ? Envoi sidechain créé (clic droit → Sidechain to this track) ? Seuil SC pas trop haut (essaie −30 dB) ? Entrée sidechain assignée dans l'onglet Processing du wrapper ?
- **Ça pompe mais pas en rythme** : en Sync, vérifie que le transport du DAW joue ; essaie Shift pour recaler, ou le mode Sidechain si ton kick est hors grille.
- **Clics** : augmente le Lissage.
- **« Essai terminé »** : active ta clé dans le panneau licence, ou achète-la via le bouton « Acheter sur Payhip ».
- **« Clé invalide »** : copie la clé entière depuis l'e-mail d'achat (96 caractères, elle commence par `MWP2.`), sans espace ni retour à la ligne. Si le message dit « autre machine », clique simplement sur **Activer** sur le nouvel ordinateur.

## Démo audio

`demo/melowave-pump-demo.wav` : 2 mesures dry puis 2 mesures pompées (128 BPM, kick + pad). Le fichier `-dry.wav` est la référence sans effet.

## Technique

JUCE 8, C++17, VST3 + AU + Standalone. Moteur DSP original (`Source/PumpEngine.h`, testé par `tests/engine_test.cpp`). © 2026 MeloWave Studio — code sous licence MIT (voir LICENSE), JUCE sous sa propre licence.
