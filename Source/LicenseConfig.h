// MeloWave Pump - configuration licence / ventes (Payhip, 100 % PayPal)
// Vente via Payhip (plan gratuit) : chaque achat délivre une clé signée
// RSA du pool généré par tools/keygen.py. Essai 14 jours, remboursement
// 14 jours. L'URL boutique ci-dessous est un placeholder à remplacer par
// l'URL réelle de la boutique Payhip de Nathan dès sa création.
#pragma once
namespace mwpump::licenseconfig {
inline constexpr const char* PAYHIP_PRODUCT_URL = "https://payhip.com/"; // TODO: URL boutique réelle
inline constexpr const char* PRODUCT_CODE = "PUMP";
inline constexpr int MAX_ACTIVATIONS = 3;
inline constexpr int TRIAL_DAYS = 14;
} // namespace mwpump::licenseconfig
