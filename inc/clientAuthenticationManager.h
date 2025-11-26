/// @file clientAuthenticationManager.h
/// @brief Déclaration de la classe AuthenticationManager pour le client
/// @authors Reagan Li et Gabriel Suarez Munix
/// @date 2025/11/26

#include <opencv2/opencv.hpp>
#include <optional>
#include <string>

constexpr const char *AUTH_FILE{"auth.txt"};
constexpr int AUTH_PORT{4098};

/// @class AuthenticationManager
/// @brief Gère l'analyse QR et l'authentification (processus enfant)
class AuthenticationManager {
public:
  /// @brief Analyse une image pour détecter un QR code
  /// @param image L'image à analyser
  /// @return Le contenu du QR code, ou std::nullopt si aucun QR détecté
  static std::optional<std::string> AnalyserQRCode(const cv::Mat &image);

  /// @brief Valide les credentials contre auth.txt
  /// @param credentials Chaîne format "user:password"
  /// @return true si valide, false sinon
  static bool ValiderCredentials(const std::string &credentials);

  /// @brief Envoie le résultat d'authentification au serveur enfant
  /// @param resultat Le caractère à envoyer ('n', 'v', ou 'b')
  /// @return Code de sortie du processus enfant
  static int EnvoyerResultatAuthentification(char resultat);

  /// @brief Processus enfant complet d'authentification
  /// @param image L'image à analyser
  /// @return Code de sortie (0 = succès)
  static int ProcessusEnfantAuthentification(const cv::Mat &image);
};