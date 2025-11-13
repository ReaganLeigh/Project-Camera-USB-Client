#include "client.h"
#include <iostream>

int main() {
  ImageManager imageManager{};
  if (!imageManager.CreerRepertoire()) {
    std::cerr << "Erreur fatale: Impossible de créer le répertoire images"
              << std::endl;
    return 1;
  }
  imageManager.ViderRepertoire();

  NetworkManager networkManager{};
  if (!networkManager.ConnecterAuServeur()) {

    std::cerr << "Erreur fatale: Impossible de se connecter au serveur"
              << std::endl;
    return 1;
  }

  DisplayManager displayManager{};
  displayManager.CreerFenetre();

  ProtocolHandler protocolHandler{networkManager, displayManager, imageManager};

  cv::Mat receivedImage{};
  bool continuer{true};
  bool attentChoixResolution{false};

  while (continuer) {
    const int key = displayManager.AttendreTouche();

    if (attentChoixResolution) {

      if (ResolutionManager::EstChoixValide(key)) {
        const int choix = ResolutionManager::ConvertirChoix(key);
        if (!ResolutionManager::EnvoyerNouvelleResolution(networkManager,
                                                          choix)) {
          std::cerr << "Erreur: Échec d'envoi de la nouvelle résolution"
                    << std::endl;
          break;
        }

        const auto reponseOpt = networkManager.RecevoirCaractere();
        if (reponseOpt.has_value() && reponseOpt.value() == 'o') {

          std::cout << "Résolution changée avec succès" << std::endl;
          imageManager.ViderRepertoire();
          imageManager.ReinitialiserCompteur();
        } else {
          std::cerr << "Erreur: Le serveur a refusé le changement de résolution"
                    << std::endl;
        }

        attentChoixResolution = false;
        continue;
      } else if (key != -1) {
        std::cout << "Choix invalide. Utilisez les touches 0, 1, 2 ou 3"
                  << std::endl;
      }

      if (!networkManager.EnvoyerCaractere('c')) {
        std::cerr << "Erreur: Échec d'envoi de la commande" << std::endl;
        break;
      }
      continuer = protocolHandler.TraiterReponse('c', receivedImage);
      continue;
    }

    char message = protocolHandler.DeterminerMessage(key);

    if (message == 'r') {
      ResolutionManager::AfficherMenu();
      attentChoixResolution = true;
      continue;
    }

    if (!networkManager.EnvoyerCaractere(message)) {
      std::cerr << "Erreur: Échec d'envoi de la commande au serveur"
                << std::endl;
      break;
    }

    continuer = protocolHandler.TraiterReponse(message, receivedImage);
  }

  std::cout << "Arrêt du client..." << std::endl;
  std::cout << "Client arrêté proprement" << std::endl;

  return 0;
}