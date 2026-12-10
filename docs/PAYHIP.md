# MeloWave Pump — fiche Payhip (vente 100 % PayPal)

Décision de Nathan (2026-12-10) : vendre 100 % PayPal via **Payhip plan Free Forever** (0 €/mois, 5 % par vente), sans Gumroad. Prix : **14 €**. Net estimé par vente : 14 − 0,70 (Payhip 5 %) − ~0,76 (PayPal ~2,9 % + 0,35 €) ≈ **12,54 €**, avant l'effet TVA selon le pays de l'acheteur (Payhip gère la TVA numérique UE/UK).

## Produit

- **Titre** : MeloWave Pump — Sidechain & Ducking (VST3)
- **Prix** : 14 € (EUR)
- **Couverture** : `docs/payhip-cover.png`
- **Fichier livré** : `MeloWavePump-Windows.zip` (zip de la release GitHub) + guide FL Studio (README)
- **Clés de licence** : importer `tools/keys/pool.csv` (10 000 clés signées Ed25519 générées par `tools/keygen.py`, une clé délivrée par achat, 96 caractères chacune — sous la limite Payhip de 100). Le pool et la clé privée ne sont jamais dans le dépôt git : régénérer le pool avec `python3 tools/keygen.py` sur la machine de Nathan (la paire Ed25519 existante est réutilisée).
- **Réglages conseillés** : téléchargements limités (ex. 5), TVA UE/UK gérée par Payhip (réglage par défaut), remboursement 14 jours annoncé dans la description.

## Description (prête à coller)

MeloWave Pump donne à tes basses, pads et accords le fameux effet « pump » du sidechain, sans routage compliqué : pose le plugin sur ta piste, il duck en rythme avec le tempo de ton DAW.

- 12 formes de courbes prêtes (Classic, Tight, Punchy, Bounce, Trance Gate, Offbeat…) + courbe custom dessinable à la souris (8 points)
- Rythmes de 1/1 à 1/16 et triolets, réglages Mix, Courbe, Lissage et Décalage
- 3 modes de déclenchement : Sync (tempo du DAW), Sidechain (ton vrai kick), MIDI (tes notes)
- Multibande : graves, médiums et aigus pompés séparément
- Presets EDM, House, Techno, Trance et Hardstyle
- Latence zéro, tous les paramètres automatisables
- Formats : VST3 (Windows, macOS, Linux), AU (macOS). Pensé pour FL Studio.

Essai gratuit 14 jours toutes fonctions (télécharge le plugin, il fonctionne en essai). Après achat, ta clé de licence arrive par e-mail : colle-la dans le plugin pour l'activer (3 activations). Remboursement 14 jours.

EN: MeloWave Pump is an instant sidechain/ducking effect: 12 preset curves plus a drawable custom curve, Sync/Sidechain/MIDI triggering, 3-band ducking, zero latency, full automation. VST3 (Win/Mac/Linux) + AU (Mac). 14-day free trial, license key delivered by email, 14-day refund.

## Tags

sidechain, vst3, fl studio, edm, ducking, hardstyle, plugin audio, melowave, pump, music production

## Licence — comment ça marche

- Chaque clé du pool est signée Ed25519 : `MWP2.<base64url(serial 4 octets + signature 64 octets)>`, message signé `PUMP|<serial>|3`.
- Le plugin embarque uniquement la clé publique (`Source/LicensePublicKey.h`) et vérifie hors-ligne : aucune connexion requise pour activer.
- La clé privée (`tools/keys/private.pem`) reste chez Nathan : sauvegarde-la hors du PC (clé USB / gestionnaire de mots de passe). Sans elle, impossible de générer de nouvelles clés valides.
- Limite v1 assumée : la signature prouve un achat authentique et la clé se lie à la machine d'activation, mais le comptage strict des 3 activations entre machines demandera un petit serveur de licences (v1.1). Une clé partagée publiquement resterait techniquement valide : surveiller les partages et régénérer un nouveau pool (nouvelle paire) si besoin — les anciennes clés resteraient valides pour les acheteurs honnêtes tant que le plugin embarque l'ancienne clé publique ; un changement de paire impose une mise à jour du plugin.

## Étapes restantes avant publication

1. Nathan crée le compte Payhip gratuit et connecte son PayPal (Account → Settings → Payment Details → Connect PayPal ; en France, un PayPal personnel vérifié suffit).
2. Créer la fiche produit (textes ci-dessus), joindre le zip Windows de la release, importer `pool.csv` dans les clés de licence.
3. Remplacer `PAYHIP_PRODUCT_URL` dans `Source/LicenseConfig.h` par l'URL réelle de la boutique, rebuild + nouvelle release.
4. Achat test (coupon 100 % ou produit test) : vérifier e-mail, clé acceptée par le plugin, téléchargement.
5. Publication après approbation de Nathan. Bundle Tune + Pump (35 € envisagé) une fois Tune migré aussi sur Payhip.
6. Légal : revenus à déclarer en France (auto-entrepreneur recommandé) ; Payhip gère la TVA UE/UK, pas l'impôt sur le revenu.
