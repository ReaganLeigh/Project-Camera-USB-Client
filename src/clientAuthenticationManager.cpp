#include "client.h"
#include <arpa/inet.h>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <netinet/in.h>
#include <sstream>
#include <sys/socket.h>
#include <unistd.h>
#include <zbar.h>

std::optional<std::string>
AuthenticationManager::AnalyserQRCode(const cv::Mat &image) {
  cv::Mat grayImage;
  if (image.channels() == 3) {
    cv::cvtColor(image, grayImage, cv::COLOR_BGR2GRAY);
  } else {
    grayImage = image;
  }

  zbar::ImageScanner scanner;
  scanner.set_config(zbar::ZBAR_NONE, zbar::ZBAR_CFG_ENABLE, 1);

  zbar::Image zbarImage(grayImage.cols, grayImage.rows, "Y800", grayImage.data,
                        grayImage.cols * grayImage.rows);

  int result = scanner.scan(zbarImage);

  if (result > 0) {
    for (zbar::Image::SymbolIterator symbol = zbarImage.symbol_begin();
         symbol != zbarImage.symbol_end(); ++symbol) {
      std::string data = symbol->get_data();
      return data;
    }
  }

  return std::nullopt;
}

bool AuthenticationManager::ValiderCredentials(const std::string &credentials) {
  std::ifstream authFile(AUTH_FILE);

  if (!authFile.is_open()) {
    std::cerr << "Impossible d'ouvrir " << AUTH_FILE << std::endl;
    return false;
  }

  std::string line;
  while (std::getline(authFile, line)) {
    line.erase(remove_if(line.begin(), line.end(), isspace), line.end());

    if (line == credentials) {
      authFile.close();
      return true;
    }
  }

  authFile.close();
  return false;
}

int AuthenticationManager::EnvoyerResultatAuthentification(char resultat) {
  int authSocket = socket(AF_INET, SOCK_STREAM, 0);
  if (authSocket == -1) {
    std::cerr << "Échec de création du socket" << std::endl;
    return 1;
  }

  sockaddr_in servAddr{};
  servAddr.sin_family = AF_INET;
  servAddr.sin_port = htons(AUTH_PORT);

  if (inet_pton(AF_INET, SERVER_IP, &servAddr.sin_addr) <= 0) {
    std::cerr << "Adresse IP invalide" << std::endl;
    close(authSocket);
    return 1;
  }

  if (connect(authSocket, (sockaddr *)&servAddr, sizeof(servAddr)) < 0) {
    std::cerr << "Échec de connexion au port " << AUTH_PORT << std::endl;
    close(authSocket);
    return 1;
  }

  if (send(authSocket, &resultat, 1, 0) != 1) {
    std::cerr << "Échec d'envoi du résultat" << std::endl;
    close(authSocket);
    return 1;
  }

  close(authSocket);
  return 0;
}

int AuthenticationManager::ProcessusEnfantAuthentification(
    const cv::Mat &image) {
  auto qrDataOpt = AnalyserQRCode(image);

  if (!qrDataOpt.has_value()) {
    return EnvoyerResultatAuthentification('n');
  }

  std::string qrData = qrDataOpt.value();
  bool estValide = ValiderCredentials(qrData);

  if (estValide) {
    return EnvoyerResultatAuthentification('v');
  } else {
    return EnvoyerResultatAuthentification('b');
  }
}