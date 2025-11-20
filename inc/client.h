#include <opencv2/opencv.hpp>
#include <optional>
#include <string>

constexpr int SERVER_PORT{4099};
constexpr int BUFFER_SIZE{2};
constexpr int KEY_WAIT_MS{30};
constexpr const char *WINDOW_NAME{"Surveillance vidéo"};
constexpr const char *SERVER_IP{"192.168.7.2"};
constexpr const char *IMAGE_DIRECTORY{"images"};
constexpr int RESOLUTION_COUNT{4};
extern const int RESOLUTIONS[RESOLUTION_COUNT][2];

/// @enum ActionUtilisateur
/// @brief Actions possibles que l'utilisateur peut effectuer via le clavier
enum class ActionUtilisateur {
  /// @brief Continuer la surveillance normale
  Continuer,

  /// @brief Demander l'arrêt du système
  VeutQuitter,

  /// @brief Changer la résolution de la caméra
  VeutChangerResolution,

  /// @brief Aucune action particulière
  AucuneAction
};

/// @struct ToucheClavier
/// @brief Représente une touche clavier avec son code et l'action associée
struct ToucheClavier {
  /// @brief Code de la touche pressée
  int code;

  /// @brief Action à effectuer
  ActionUtilisateur action;

  /// @brief Interprète un code de touche et le convertit en action
  /// @param keyCode Le code de la touche à interpréter (-1 si aucune touche)
  /// @return Structure ToucheClavier contenant le code et l'action associée
  static ToucheClavier Interpreter(int keyCode) {
    if (keyCode == -1) {
      return {keyCode, ActionUtilisateur::Continuer};
    }
    if (keyCode == 'q' || keyCode == 'Q') {
      return {keyCode, ActionUtilisateur::VeutQuitter};
    }
    if (keyCode == 'r' || keyCode == 'R') {
      return {keyCode, ActionUtilisateur::VeutChangerResolution};
    }
    return {keyCode, ActionUtilisateur::Continuer};
  }
};

/// @class NetworkManager
/// @brief Gère la connexion TCP/IP au serveur et la communication.
class NetworkManager {
public:
  /// @brief Constructeur par défaut.
  NetworkManager();
  /// @brief Destructeur par défaut.
  ~NetworkManager();

  NetworkManager(const NetworkManager &) = delete;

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

  /// @brief Envoie la commande 'c' pour demander une image.
  /// @return true si succès, false sinon
  bool DemanderUneImage() const;

  /// @brief Envoie la commande 'k' pour demander l'arrêt.
  /// @return true si succès, false sinon
  bool DemanderArret() const;

  /// @brief Reçoit une photo complète du serveur.
  /// @return L'image reçue, ou std::nullopt si erreur
  std::optional<cv::Mat> RecevoirLaPhoto() const;

private:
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

/// @class DisplayManager
/// @brief Gère la fenêtre OpenCV et l'affichage des images.
class DisplayManager {
public:
  /// @brief Default Constructor
  DisplayManager();
  /// @brief Default Destructor
  ~DisplayManager();

  DisplayManager(const DisplayManager &) = delete;

  DisplayManager &operator=(const DisplayManager &) = delete;

  /// @brief Crée la fenêtre d'affichage.
  void CreerFenetre();

  /// @brief Affiche une image dans la fenêtre.
  /// @param image L'image à afficher
  void AfficherImage(const cv::Mat &image) const;

  /// @brief Attend une touche pendant KEY_WAIT_MS millisecondes.
  /// @return Le code de la touche pressée, ou -1 si aucune touche
  int AttendreTouche() const;

  /// @brief Affiche une photo dans la fenêtre.
  /// @param image L'image à afficher
  void MontrerLaPhoto(const cv::Mat &image) const;

  /// @brief Écoute le clavier et retourne l'action utilisateur associée.
  /// @return Structure ToucheClavier contenant le code et l'action
  ToucheClavier EcouterClavier() const;

  /// @brief Affiche un écran noir avec le message "Lumiere insuffisante".
  void AfficherEcranNoir() const;

private:
  bool _fenetreCreee;
};

/// @class ImageManager
/// @brief Gère la création du répertoire images et la sauvegarde des
/// captures.Maintient un compteur d'images et assure la gestion du système de
/// fichiers.
class ImageManager {
public:
  /// @brief Default Constructor
  ImageManager();

  /// @brief Crée le répertoire images s'il n'existe pas.
  /// @return true si succès ou si le répertoire existe déjà, false sinon
  bool CreerRepertoire() const;

  /// @brief Vide le contenu du répertoire images.
  /// @return true si succès, false sinon
  bool ViderRepertoire() const;

  /// @brief Sauvegarde une image au format PNG. Nomme le fichier "image-N.png"
  /// où N est le compteur actuel. Incrémente le compteur uniquement si la
  /// sauvegarde réussit.
  /// @param image L'image à sauvegarder
  void SauvegarderImage(const cv::Mat &image);

  /// @brief Réinitialise le compteur d'images à 0.
  void ReinitialiserCompteur();

  /// @brief Vide le répertoire et réinitialise le compteur à 0.
  void RecommencerAZero();

private:
  int _compteurImages;
};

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

  /// @brief Envoie la nouvelle résolution au serveur et attend confirmation.
  /// @param network Référence vers le gestionnaire réseau
  /// @param choix L'indice de résolution choisi (0-3)
  /// @return true si le serveur confirme, false sinon
  static bool ChangerVers(const NetworkManager &network, int choix);
};

/// @class ProtocolHandler
/// @brief Gère la logique du protocole de communication client-serveur. Traite
/// les réponses du serveur et coordonne les actions entre les différents
/// gestionnaires côté client.
class ProtocolHandler {
public:
  /// @brief Constructeur
  /// @param network Référence vers le gestionnaire réseau
  /// @param display Référence vers le gestionnaire d'affichage
  /// @param imageManager Référence vers le gestionnaire d'images
  ProtocolHandler(NetworkManager &network, DisplayManager &display,
                  ImageManager &imageManager);

  /// @brief Détermine le message à envoyer selon la touche pressée.
  /// @param key Le code de touche reçu
  /// @return Le caractère de commande ('c', 'k', 'r')
  char DeterminerMessage(int key) const;

  /// @brief Traite la réponse du serveur selon le message envoyé.
  /// @param messageEnvoye Le message qui a été envoyé
  /// @param receivedImage Référence où stocker l'image reçue
  /// @return true pour continuer, false pour arrêter
  bool TraiterReponse(char messageEnvoye, cv::Mat &receivedImage);

  /// @brief Vérifie si le bouton a été pressé côté serveur.
  /// @return true si le bouton a été pressé, false sinon
  bool VerifierBouton();

  /// @brief Reçoit une image du serveur et l'affiche, gère les messages
  /// spéciaux.
  /// @return true pour continuer, false pour arrêter
  bool RecevoirEtAfficherImage();

  /// @brief Attend la confirmation d'arrêt du serveur.
  /// @return true si le serveur a confirmé, false sinon
  bool ServeurAConfirme();

private:
  NetworkManager &_network;
  DisplayManager &_display;
  ImageManager &_imageManager;
};