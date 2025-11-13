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
  std::cout << "Début de la surveillance vidéo" << std::endl;

  cv::Mat photoRecue{};
  bool continuerLaSurveillance{true};
  bool enAttenteDeResolution{false};

  while (continuerLaSurveillance) {
    const ToucheClavier touche = displayManager.EcouterClavier();
    if (enAttenteDeResolution) {
      if (ResolutionManager::EstChoixValide(touche.code)) {
        const int choix = ResolutionManager::ConvertirChoix(touche.code);

        if (ResolutionManager::ChangerVers(networkManager, choix)) {
          std::cout << "Résolution changée avec succès" << std::endl;
          imageManager.RecommencerAZero();
        } else {
          std::cerr << "Erreur: Le serveur a refusé le changement de résolution"
                    << std::endl;
        }

        enAttenteDeResolution = false;
        continue;
      } else if (touche.code != -1) {
        std::cout << "Choix invalide. Utilisez les touches 0, 1, 2 ou 3"
                  << std::endl;
      }

      if (!networkManager.DemanderUneImage()) {
        std::cerr << "Erreur: Échec d'envoi de la commande" << std::endl;
        break;
      }
      continuerLaSurveillance = protocolHandler.RecevoirEtAfficherImage();
      continue;
    }

    switch (touche.action) {
    case ActionUtilisateur::VeutQuitter:
      std::cout << "L'utilisateur veut arrêter..." << std::endl;
      if (!networkManager.DemanderArret()) {
        std::cerr << "Erreur: Échec d'envoi de la commande d'arrêt"
                  << std::endl;
        continuerLaSurveillance = false;
      } else if (protocolHandler.ServeurAConfirme()) {
        std::cout << "Arrêt confirmé par le serveur" << std::endl;
        continuerLaSurveillance = false;
      }
      break;

    case ActionUtilisateur::VeutChangerResolution:
      std::cout << "L'utilisateur veut changer la résolution" << std::endl;
      ResolutionManager::AfficherMenu();
      enAttenteDeResolution = true;
      break;

    case ActionUtilisateur::Continuer:
    default:
      if (!networkManager.DemanderUneImage()) {
        std::cerr << "Erreur: Échec d'envoi de la commande au serveur"
                  << std::endl;
        continuerLaSurveillance = false;
      } else {
        continuerLaSurveillance = protocolHandler.RecevoirEtAfficherImage();
      }
      break;
    }
  }

  std::cout << "Arrêt du client..." << std::endl;
  std::cout << "Client arrêté proprement" << std::endl;

  return 0;
}