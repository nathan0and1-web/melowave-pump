// MeloWave Pump - configuration licence / ventes (Payhip, 100 % PayPal)
// Vente via Payhip (plan gratuit) : chaque achat délivre une clé signée
// Ed25519 (format MWP2, 96 caractères) du pool généré par
// tools/keygen.py. Essai 14 jours, remboursement 14 jours.
#pragma once
namespace mwpump::licenseconfig {
inline constexpr const char* PAYHIP_PRODUCT_URL = "https://payhip.com/b/kOoXF";
inline constexpr const char* PRODUCT_CODE = "PUMP";
inline constexpr int MAX_ACTIVATIONS = 3;
inline constexpr int TRIAL_DAYS = 14;
} // namespace mwpump::licenseconfig
