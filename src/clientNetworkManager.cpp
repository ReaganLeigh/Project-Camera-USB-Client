#include "client.h"
#include <arpa/inet.h>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>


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