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
#include <string>
#include <sys/types.h>
#include <sys/wait.h>

constexpr int SERVER_PORT{4099};
constexpr int BUFFER_SIZE{2};
constexpr int KEY_WAIT_MS{30};
constexpr const char *WINDOW_NAME{"Surveillance vidéo"};
constexpr const char *SERVER_IP{"192.168.7.2"};
constexpr const char *IMAGE_DIRECTORY{"images"};
constexpr const char *AUTH_FILE{"auth.txt"};
constexpr int RESOLUTION_COUNT{4};
constexpr int AUTH_PORT{4098};
extern const int RESOLUTIONS[RESOLUTION_COUNT][2];

/// @enum ActionUtilisateur
/// @brief Énumération des actions possibles de l'utilisateur
enum class ActionUtilisateur {
  /// @brief Continue la surveillance normale
  Continuer,

  /// @brief Demande l'arrêt du système
  VeutQuitter,

  /// @brief Demande un changement de résolution
  VeutChangerResolution,

  /// @brief Aucune action détectée
  AucuneAction
};

/// @struct ToucheClavier
/// @brief Représente une touche pressée et l'action associée
struct ToucheClavier {
  /// @brief Code de la touche pressée
  int code;

  /// @brief Action correspondante
  ActionUtilisateur action;

  /// @brief Interprète un code de touche en action utilisateur
  /// @param keyCode Le code de la touche à interpréter
  /// @return Structure ToucheClavier avec le code et l'action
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

/// @class DisplayManager
/// @brief Gère la fenêtre OpenCV et l'affichage des images.
class DisplayManager {
public:
  /// @brief Constructeur par défaut
  DisplayManager();

  /// @brief Destructeur - ferme la fenêtre OpenCV
  ~DisplayManager();

  /// @brief Constructeur de copie supprimé
  /// @param other Référence vers l'objet à copier
  DisplayManager(const DisplayManager &) = delete;

  /// @brief Opérateur d'assignation supprimé
  /// @param other Référence vers l'objet à assigner
  /// @return Référence vers DisplayManager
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

/// @class ImageManager
/// @brief Gère la création du répertoire images et la sauvegarde des
/// captures.Maintient un compteur d'images et assure la gestion du système de
/// fichiers.
class ImageManager {
public:
  /// @brief Constructeur par défaut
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

  /// @brief Vide le répertoire et réinitialise le compteur
  void RecommencerAZero();

private:
  /// @brief Compteur pour nommer les images (image-N.png)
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

  /// @brief Change la résolution de la caméra
  /// @param network Référence vers le gestionnaire réseau
  /// @param choix L'indice de résolution choisi (0-3)
  /// @return true si succès, false sinon
  static bool ChangerVers(const NetworkManager &network, int choix);
};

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

  /// @brief Reçoit et affiche une image avec gestion des modes spéciaux
  /// @return true pour continuer, false pour arrêter
  bool RecevoirEtAfficherImage();

  /// @brief Vérifie si le serveur a confirmé l'arrêt
  /// @return true si confirmation reçue, false sinon
  bool ServeurAConfirme();

private:
  /// @brief Référence vers le gestionnaire réseau
  NetworkManager &_network;

  /// @brief Référence vers le gestionnaire d'affichage
  DisplayManager &_display;

  /// @brief Référence vers le gestionnaire d'images
  ImageManager &_imageManager;
};