# MeloWave Pump — état commercial

- **Produit** : MeloWave Pump v1.0.1, plugin VST3 de sidechain/ducking (code original).
- **Prix** : 14 € (choisi par Nathan le 2026-12-10, aligné Kickstart 2 à 14 €).
- **Canal de vente retenu** : Payhip plan Free Forever (0 €/mois, 5 % par vente), argent direct sur le PayPal de Nathan au moment de la vente. Net estimé ≈ 12,54 €/vente après Payhip + PayPal.
- **Essai** : 14 jours toutes fonctions. **Remboursement** : 14 jours. **Activations** : 3 par clé.
- **Licence** : clés signées Ed25519 au format MWP2 (96 caractères, pool de 10 000 généré par `tools/keygen.py`, à importer dans Payhip). Vérification 100 % hors-ligne dans le plugin. Clé privée chez Nathan uniquement (`tools/keys/private.pem`, jamais committée).
- **Ancien brouillon Gumroad** (tybyn) : laissé non publié, hors voie de vente depuis le pivot PayPal du 2026-12-10.

## Reste à faire avant mise en vente

1. Compte Payhip créé par Nathan + PayPal connecté (vérification à la source ensuite).
2. Fiche produit Payhip créée (voir `docs/PAYHIP.md`), zip Windows joint, pool de clés importé.
3. URL réelle de la boutique reportée dans `Source/LicenseConfig.h` + rebuild/release.
4. Achat test complet (e-mail → clé → activation dans FL Studio).
5. Publication après approbation de Nathan.
6. Déclaration des revenus en France (auto-entrepreneur recommandé) ; TVA UE/UK gérée par Payhip.

## Idées ensuite

- Bundle MeloWave Tune + Pump à 35 € (contre 43 € séparés) une fois Tune migré sur Payhip.
- Serveur de licences v1.1 pour le comptage strict des 3 activations et la révocation.
- Pool de clés à régénérer avant épuisement des 10 000 (même paire Ed25519, `python3 tools/keygen.py`).
