/// @file clientResolutionManager.h
/// @brief Déclaration de la classe ResolutionManager pour le client
/// @authors Reagan Li et Gabriel Suarez Muniz
/// @date 2025/11/26

class NetworkManager;
constexpr int RESOLUTION_COUNT{4};
extern const int RESOLUTIONS[RESOLUTION_COUNT][2];

/// @class ResolutionManager
/// @brief Gère l'affichage des resolution et l'envoi des changements de
/// résolution.
class ResolutionManager {
public:
  /// @brief Affiche le menu de sélection de résolution dans la terminal
  static void AfficherMenu();

  /// @brief Envoie une demande de changement de résolution au serveur
  /// @param network Référence vers le gestionnaire réseau
  /// @param choix L'indice de résolution choisi (0-3)
  /// @return true si succès, false sinon
  static bool EnvoyerNouvelleResolution(const NetworkManager &network,
                                        int choix);

  /// @brief Vérifie si un choix de résolution est valide.
  /// @param key Le code de touche reçu
  /// @return true si c'est '0', '1', '2' ou '3', false sinon
  static bool EstChoixValide(int key);

  /// @brief Convertit un code de touche en indice de résolution.
  /// @param key Le code de touche ('0' à '3')
  /// @return L'indice correspondant (0 à 3)
  static int ConvertirChoix(int key);

  /// @brief Change la résolution de la caméra
  /// @param network Référence vers le gestionnaire réseau
  /// @param choix L'indice de résolution choisi (0-3)
  /// @return true si succès, false sinon
  static bool ChangerVers(const NetworkManager &network, int choix);
};
