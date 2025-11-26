/// @file clientDisplayManager.h
/// @brief Déclaration de la classe DisplayManager pour le client
/// @authors Reagan Li et Gabriel Suarez Muniz
/// @date 2025/11/26

#include <opencv2/opencv.hpp>

constexpr int KEY_WAIT_MS{30};
constexpr const char *WINDOW_NAME{"Surveillance vidéo"};

// Forward declarations
enum class ActionUtilisateur;
struct ToucheClavier;

/// @class DisplayManager
/// @brief Gère la fenêtre OpenCV et l'affichage des images.
class DisplayManager {
public:
  /// @brief Constructeur par défaut
  DisplayManager();

  /// @brief Destructeur - ferme la fenêtre OpenCV
  ~DisplayManager();

  /// @brief Constructeur de copie supprimé
  DisplayManager(const DisplayManager &) = delete;

  /// @brief Opérateur d'assignation supprimé
  DisplayManager &operator=(const DisplayManager &) = delete;

  /// @brief Crée la fenêtre d'affichage.
  void CreerFenetre();

  /// @brief Affiche une image dans la fenêtre.
  /// @param image L'image à afficher
  void AfficherImage(const cv::Mat &image) const;

  /// @brief Attend une touche pendant KEY_WAIT_MS millisecondes.
  /// @return Le code de la touche pressée, ou -1 si aucune touche
  int AttendreTouche() const;

  /// @brief Montre l'image
  /// @param image L'image a montrer
  void MontrerLaPhoto(const cv::Mat &image) const;

  /// @brief Écoute le clavier et retourne la touche interprétée
  /// @return Structure ToucheClavier avec le code et l'action
  ToucheClavier EcouterClavier() const;

  /// @brief Affiche un écran noir avec message "Lumiere insuffisante"
  void AfficherEcranNoir() const;

private:
  /// @brief Indique si la fenêtre a été créée
  bool _fenetreCreee;
};