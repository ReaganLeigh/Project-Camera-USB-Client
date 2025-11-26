#include "client.h"
#include <iostream>

int main() {
  ImageManager imageManager{};
  if (!imageManager.CreerRepertoire()) {
    std::cerr << "Impossible de créer le répertoire images" << std::endl;
    return 1;
  }
  imageManager.ViderRepertoire();

  NetworkManager networkManager{};
  if (!networkManager.ConnecterAuServeur()) {
    std::cerr << "Impossible de se connecter au serveur" << std::endl;
    return 1;
  }

  DisplayManager displayManager{};
  displayManager.CreerFenetre();

  ProtocolHandler protocolHandler{networkManager, displayManager, imageManager};

  cv::Mat photoRecue{};
  bool continuerLaSurveillance{true};
  bool enAttenteDeResolution{false};

  while (continuerLaSurveillance) {
    int status;
    pid_t terminatedPid = waitpid(-1, &status, WNOHANG); ///
    if (terminatedPid > 0) {                             ///
    } ///

    const ToucheClavier touche = displayManager.EcouterClavier();
    if (enAttenteDeResolution) {
      if (ResolutionManager::EstChoixValide(touche.code)) {
        const int choix = ResolutionManager::ConvertirChoix(touche.code);

        if (ResolutionManager::ChangerVers(networkManager, choix)) {
        }

        enAttenteDeResolution = false;
      } else if (touche.code != -1) {
        std::cout << "Choix invalide. Utiliser les touches 0, 1, 2 ou 3"
                  << std::endl;
      }

      if (!networkManager.DemanderUneImage()) {
        break;
      }
      continuerLaSurveillance = protocolHandler.RecevoirEtAfficherImage();
      continue;
    }

    switch (touche.action) {
    case ActionUtilisateur::VeutQuitter:
      if (!networkManager.DemanderArret()) {
        continuerLaSurveillance = false;
      } else if (protocolHandler.ServeurAConfirme()) {
        continuerLaSurveillance = false;
      }
      break;

    case ActionUtilisateur::VeutChangerResolution:
      if (!networkManager.EnvoyerCaractere('r')) {
        continuerLaSurveillance = false;
      } else {
        auto reponseOpt = networkManager.RecevoirCaractere();
        if (!reponseOpt.has_value()) {
          continuerLaSurveillance = false;
        } else if (reponseOpt.value() == 'd') {
          displayManager.AfficherEcranNoir();
        } else if (reponseOpt.value() == 'o') {
          ResolutionManager::AfficherMenu();
          enAttenteDeResolution = true;
        }
      }
      break;

    case ActionUtilisateur::Continuer:
    default:
      if (!networkManager.DemanderUneImage()) {
        continuerLaSurveillance = false;
      } else {
        continuerLaSurveillance = protocolHandler.RecevoirEtAfficherImage();
      }
      break;
    }
  }

  std::cout << "Arrêt demandé" << std::endl;
  return 0;
}