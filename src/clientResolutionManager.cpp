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

void ResolutionManager::AfficherMenu() {
  std::cout << "Options de resolutions:" << std::endl;
  std::cout << "  0 : 176 x 144" << std::endl;
  std::cout << "  1 : 432 x 240" << std::endl;
  std::cout << "  2 : 800 x 600" << std::endl;
  std::cout << "  3 : 960 x 720" << std::endl;
  std::cout << "  Faites votre choix: " << std::endl;
}

bool ResolutionManager::EnvoyerNouvelleResolution(const NetworkManager &network,
                                 const int RESOLUTIONS[RESOLUTION_COUNT][2] = {
    {176, 144}, {432, 240}, {800, 600}, {960, 720}};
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