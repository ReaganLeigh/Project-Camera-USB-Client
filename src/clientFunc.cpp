#include "client.h"
#include <arpa/inet.h>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

const int RESOLUTIONS[RESOLUTION_COUNT][2] = {
    {176, 144}, {432, 240}, {800, 600}, {960, 720}};
NetworkManager::NetworkManager() : _sock{-1} {}

NetworkManager::~NetworkManager() {
  if (_sock != -1) {
    close(_sock);
  }
}

bool NetworkManager::ConnecterAuServeur() {
  _sock = CreerSocket();
  if (_sock == -1) {
    return false;
  }

  sockaddr_in servAddr{};
  servAddr.sin_family = AF_INET;
  servAddr.sin_port = htons(SERVER_PORT);

  if (inet_pton(AF_INET, SERVER_IP, &servAddr.sin_addr) <= 0) {
    std::cerr << "Adresse IP invalide: " << SERVER_IP << std::endl;
    return false;
  }

  if (connect(_sock, (sockaddr *)&servAddr, sizeof(servAddr)) < 0) {
    std::cerr << "Échec de connexion au serveur " << SERVER_IP << ":"
              << SERVER_PORT << std::endl;
    return false;
  }

  std::cout << "Connecté au serveur " << SERVER_IP << ":" << SERVER_PORT
            << std::endl;
  return true;
}

bool NetworkManager::EnvoyerCaractere(char caractere) const {
  return send(_sock, &caractere, 1, 0) == 1;
}

std::optional<char> NetworkManager::RecevoirCaractere() const {
  char buffer[BUFFER_SIZE] = {0};
  const int bytesReceived = recv(_sock, buffer, 1, 0);
  if (bytesReceived > 0) {
    return buffer[0];
  }
  return std::nullopt;
}

bool NetworkManager::EnvoyerEntier(int valeur) const {
  return send(_sock, &valeur, sizeof(valeur), 0) == sizeof(valeur);
}

bool NetworkManager::RecevoirEntier(int &valeur) const {
  return recv(_sock, &valeur, sizeof(valeur), MSG_WAITALL) == sizeof(valeur);
}

bool NetworkManager::RecevoirImage(cv::Mat &image) const {
  int rows{0};
  int cols{0};
  int type{0};
  int imageSize{0};

  if (!RecevoirMetadonnees(rows, cols, type, imageSize)) {
    std::cerr << "Échec de réception des métadonnées de l'image" << std::endl;
    return false;
  }

  image = cv::Mat(rows, cols, type);

  if (!RecevoirDonneesImage(image, imageSize)) {
    std::cerr << "Échec de réception des données de l'image" << std::endl;
    return false;
  }

  return true;
}

bool NetworkManager::DemanderUneImage() const { return EnvoyerCaractere('c'); }

bool NetworkManager::DemanderArret() const { return EnvoyerCaractere('k'); }

std::optional<cv::Mat> NetworkManager::RecevoirLaPhoto() const {
  cv::Mat photo;
  if (RecevoirImage(photo)) {
    return photo;
  }
  return std::nullopt;
}

int NetworkManager::CreerSocket() const {
  const int sock = socket(AF_INET, SOCK_STREAM, 0);
  if (sock == -1) {
    std::cerr << "Échec de création du socket" << std::endl;
  }
  return sock;
}

bool NetworkManager::RecevoirMetadonnees(int &rows, int &cols, int &type,
                                         int &imageSize) const {
  if (!RecevoirEntier(rows))
    return false;
  if (!RecevoirEntier(cols))
    return false;
  if (!RecevoirEntier(type))
    return false;
  return RecevoirEntier(imageSize);
}

bool NetworkManager::RecevoirDonneesImage(cv::Mat &image, int imageSize) const {
  char *imageData = reinterpret_cast<char *>(image.data);
  int bytesReceived{0};

  while (bytesReceived < imageSize) {
    const int result =
        recv(_sock, imageData + bytesReceived, imageSize - bytesReceived, 0);
    if (result <= 0)
      return false;
    bytesReceived += result;
  }
  return true;
}

DisplayManager::DisplayManager() : _fenetreCreee{false} {}

DisplayManager::~DisplayManager() {
  if (_fenetreCreee) {
    cv::destroyAllWindows();
  }
}

void DisplayManager::CreerFenetre() {
  cv::namedWindow(WINDOW_NAME, cv::WINDOW_AUTOSIZE);
  _fenetreCreee = true;
}

void DisplayManager::AfficherImage(const cv::Mat &image) const {
  cv::imshow(WINDOW_NAME, image);
}

int DisplayManager::AttendreTouche() const { return cv::waitKey(KEY_WAIT_MS); }

void DisplayManager::MontrerLaPhoto(const cv::Mat &image) const {
  AfficherImage(image);
}

void DisplayManager::AfficherEcranNoir() const {
  cv::Mat ecranNoir = cv::Mat::zeros(480, 640, CV_8UC3);
  cv::putText(ecranNoir, "Lumiere insuffisante", cv::Point(150, 240),
              cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(255, 255, 255), 2);
  AfficherImage(ecranNoir);
}

ToucheClavier DisplayManager::EcouterClavier() const {
  int code = AttendreTouche();
  return ToucheClavier::Interpreter(code);
}

ImageManager::ImageManager() : _compteurImages{0} {}

bool ImageManager::CreerRepertoire() const {
  if (!std::filesystem::exists(IMAGE_DIRECTORY)) {
    if (std::filesystem::create_directory(IMAGE_DIRECTORY)) {
      std::cout << "Répertoire 'images' créé" << std::endl;
      return true;
    } else {
      std::cerr << "Échec de création du répertoire 'images'" << std::endl;
      return false;
    }
  }
  return true;
}

bool ImageManager::ViderRepertoire() const {
  try {
    int count{0};
    for (const auto &entry :
         std::filesystem::directory_iterator(IMAGE_DIRECTORY)) {
      std::filesystem::remove(entry.path());
      count++;
    }
    if (count > 0) {
      std::cout << "Répertoire 'images' vidé (" << count
                << " fichiers supprimés)" << std::endl;
    }
    return true;
  } catch (const std::exception &e) {
    std::cerr << "Échec de vidage du répertoire: " << e.what() << std::endl;
    return false;
  }
}

void ImageManager::SauvegarderImage(const cv::Mat &image) {
  std::string filename = std::string(IMAGE_DIRECTORY) + "/image-" +
                         std::to_string(_compteurImages) + ".png";
  if (cv::imwrite(filename, image)) {
    std::cout << "Image sauvegardée: " << filename << std::endl;
    _compteurImages++;
  } else {
    std::cerr << "Échec de sauvegarde de l'image: " << filename << std::endl;
  }
}

void ImageManager::ReinitialiserCompteur() { _compteurImages = 0; }

void ImageManager::RecommencerAZero() {
  ViderRepertoire();
  ReinitialiserCompteur();
}

void ResolutionManager::AfficherMenu() {
  std::cout << "Options de resolutions:" << std::endl;
  std::cout << "  0 : 176 x 144" << std::endl;
  std::cout << "  1 : 432 x 240" << std::endl;
  std::cout << "  2 : 800 x 600" << std::endl;
  std::cout << "  3 : 960 x 720" << std::endl;
  std::cout << "  Faites votre choix: " << std::endl;
}

bool ResolutionManager::EnvoyerNouvelleResolution(const NetworkManager &network,
                                                  int choix) {
  const int width = RESOLUTIONS[choix][0];
  const int height = RESOLUTIONS[choix][1];

  if (!network.EnvoyerCaractere('r')) {
    std::cerr << "Échec d'envoi de la commande de résolution" << std::endl;
    return false;
  }

  if (!network.EnvoyerEntier(width)) {
    std::cerr << "Échec d'envoi de la largeur" << std::endl;
    return false;
  }

  if (!network.EnvoyerEntier(height)) {
    std::cerr << "Échec d'envoi de la hauteur" << std::endl;
    return false;
  }

  std::cout << "Nouvelle resolution:" << height << std::endl;
  return true;
}

bool ResolutionManager::EstChoixValide(int key) {
  return (key >= '0' && key <= '3');
}

int ResolutionManager::ConvertirChoix(int key) { return key - '0'; }

bool ResolutionManager::ChangerVers(const NetworkManager &network, int choix) {
  if (!EnvoyerNouvelleResolution(network, choix)) {
    return false;
  }

  auto reponseOpt = network.RecevoirCaractere();
  if (reponseOpt.has_value() && reponseOpt.value() == 'o') {
    return true;
  }

  return false;
}

ProtocolHandler::ProtocolHandler(NetworkManager &network,
                                 DisplayManager &display,
                                 ImageManager &imageManager)
    : _network{network}, _display{display}, _imageManager{imageManager} {}

char ProtocolHandler::DeterminerMessage(int key) const {
  if (key == -1)
    return 'c';
  if (key == 'q' || key == 'Q')
    return 'k';
  if (key == 'r' || key == 'R')
    return 'r';
  return 'c';
}

bool ProtocolHandler::TraiterReponse(char messageEnvoye,
                                     cv::Mat &receivedImage) {
  const auto reponseOpt = _network.RecevoirCaractere();

  if (!reponseOpt.has_value()) {
    std::cerr << "Aucune réponse du serveur" << std::endl;
    return false;
  }

  const char reponse = reponseOpt.value();

  if (messageEnvoye == 'k') {
    if (reponse == 'k') {
      std::cout << "Arrêt confirmé par le serveur" << std::endl;
      return false;
    }
  }

  if (messageEnvoye == 'c') {
    if (reponse == 'o') {
      if (_network.RecevoirImage(receivedImage)) {
        _display.AfficherImage(receivedImage);
        if (VerifierBouton()) {
          _imageManager.SauvegarderImage(receivedImage);
        }
        return true;
      } else {
        std::cerr << "Échec de réception de l'image" << std::endl;
        return false;
      }
    } else {
      std::cerr << "Réponse inattendue du serveur: " << reponse << std::endl;
      return false;
    }
  }

  if (messageEnvoye == 'r') {
    if (reponse == 'o') {
      std::cout << "Changement de résolution confirmé par le serveur"
                << std::endl;
      return true;
    } else {
      std::cerr << "Échec du changement de résolution" << std::endl;
      return false;
    }
  }

  return true;
}

bool ProtocolHandler::VerifierBouton() {
  if (!_network.EnvoyerCaractere('b')) {
    std::cerr << "Échec d'envoi de la commande de vérification du bouton"
              << std::endl;
    return false;
  }

  const auto reponseOpt = _network.RecevoirCaractere();
  if (!reponseOpt.has_value()) {
    return false;
  }

  return (reponseOpt.value() == 'b');
}

bool ProtocolHandler::RecevoirEtAfficherImage() {
  auto reponseOpt = _network.RecevoirCaractere();

  if (!reponseOpt.has_value()) {
    std::cerr << "Aucune réponse du serveur" << std::endl;
    return false;
  }

  char reponse = reponseOpt.value();

  // Gérer le cas de lumière insuffisante
  if (reponse == 'd') {
    _display.AfficherEcranNoir();
    return true; // Continuer mais en mode sombre
  }

  // Gérer le cas de problème équipement (arrêt d'urgence)
  if (reponse == 'p') {
    std::cout << "Fin urgence" << std::endl;
    return false;
  }

  if (reponse != 'o') {
    std::cerr << "Réponse inattendue du serveur" << std::endl;
    return false;
  }

  auto photoOpt = _network.RecevoirLaPhoto();
  if (!photoOpt.has_value()) {
    std::cerr << "Échec de réception de l'image" << std::endl;
    return false;
  }

  _display.MontrerLaPhoto(photoOpt.value());

  if (VerifierBouton()) {
    _imageManager.SauvegarderImage(photoOpt.value());
  }

  return true;
}

bool ProtocolHandler::ServeurAConfirme() {
  auto reponseOpt = _network.RecevoirCaractere();
  if (!reponseOpt.has_value()) {
    return false;
  }
  return (reponseOpt.value() == 'k');
}