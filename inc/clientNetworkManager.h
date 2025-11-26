/// @file client.h
/// @brief Déclarations des classes et structures pour le client de surveillance
/// vidéo
/// @authors Reagan Li et Gabriel Suarez Munix
/// @date 2025/11/20
/// @note Système de surveillance vidéo client-serveur utilisant TCP/IP et
/// OpenCV.Le client se connecte au serveur Odroid-C2 pour recevoir des images
/// en temps reels.
#include <opencv2/opencv.hpp>
#include <optional>

constexpr int SERVER_PORT{4099};
constexpr int BUFFER_SIZE{2};
constexpr const char *SERVER_IP{"192.168.7.2"};

/// @class NetworkManager
/// @brief Gère la connexion TCP/IP au serveur et la communication.
class NetworkManager {
public:
  /// @brief Constructeur par défaut
  NetworkManager();

  /// @brief Destructeur - ferme le socket
  ~NetworkManager();

  /// @brief Constructeur de copie supprimé
  /// @param other Référence vers l'objet à copier
  NetworkManager(const NetworkManager &) = delete;

  /// @brief Opérateur d'assignation supprimé
  /// @param other Référence vers l'objet à assigner
  /// @return Référence vers NetworkManager
  NetworkManager &operator=(const NetworkManager &) = delete;

  /// @brief Crée le socket et se connecte au serveur.
  /// @return true si connexion réussie, false sinon
  bool ConnecterAuServeur();

  /// @brief Envoie un caractère unique au serveur.
  /// @param caractere Le caractère à envoyer
  /// @return true si succès, false sinon
  bool EnvoyerCaractere(char caractere) const;

  /// @brief Reçoit un caractère unique du serveur (bloquant).
  /// @return Le caractère reçu, ou std::nullopt si erreur
  std::optional<char> RecevoirCaractere() const;

  /// @brief Envoie un entier (4 bytes) au serveur.
  /// @param valeur L'entier à envoyer
  /// @return true si succès, false sinon
  bool EnvoyerEntier(int valeur) const;

  /// @brief Reçoit un entier (4 bytes) du serveur avec MSG_WAITALL.
  /// @param valeur Référence où stocker l'entier reçu
  /// @return true si succès, false sinon
  bool RecevoirEntier(int &valeur) const;

  /// @brief Reçoit une image complète (métadonnées + données) du serveur.
  /// @param image Référence où stocker l'image reçue
  /// @return true si succès, false sinon
  bool RecevoirImage(cv::Mat &image) const;

  /// @brief Envoie la commande 'c' pour demander une image
  /// @return true si succès, false sinon
  bool DemanderUneImage() const;

  /// @brief Envoie la commande 'k' pour demander l'arrêt
  /// @return true si succès, false sinon
  bool DemanderArret() const;

  /// @brief Reçoit une photo du serveur
  /// @return L'image reçue, ou std::nullopt si erreur
  std::optional<cv::Mat> RecevoirLaPhoto() const;

private:
  /// @brief Descripteur du socket TCP
  int _sock;

  /// @brief Crée le socket TCP.
  /// @return Le descripteur du socket, ou -1 si erreur
  int CreerSocket() const;

  /// @brief Reçoit les métadonnées d'une image.
  /// @param rows Référence pour le nombre de lignes
  /// @param cols Référence pour le nombre de colonnes
  /// @param type Référence pour le type de matrice
  /// @param imageSize Référence pour la taille totale
  /// @return true si succès, false sinon
  bool RecevoirMetadonnees(int &rows, int &cols, int &type,
                           int &imageSize) const;

  /// @brief Reçoit les données brutes (pixels) d'une image.
  /// @param image Référence vers la matrice où stocker les pixels
  /// @param imageSize Taille totale à recevoir
  /// @return true si succès, false sinon
  bool RecevoirDonneesImage(cv::Mat &image, int imageSize) const;
};