#include "client.h"
#include <arpa/inet.h>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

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

  if (reponseOpt.value() == 'b') {
    std::cout << "Bouton pressé détecté!" << std::endl;

    auto confirmationOpt = _network.RecevoirCaractere();
    if (!confirmationOpt.has_value() || confirmationOpt.value() != 'o') {
      std::cerr << "Échec de confirmation pour l'image QR" << std::endl;
      return false;
    }

    auto photoOpt = _network.RecevoirLaPhoto();
    if (!photoOpt.has_value()) {
      std::cerr << "Échec de réception de l'image pour analyse QR" << std::endl;
      return false;
    }

    cv::Mat imageAAnalyser = photoOpt.value();

    _imageManager.SauvegarderImage(imageAAnalyser);

    pid_t pid = fork();

    if (pid < 0) {
      std::cerr << "Échec du fork()" << std::endl;
      return false;
    }

    if (pid == 0) {
      exit(AuthenticationManager::ProcessusEnfantAuthentification(
          imageAAnalyser));
    }

    std::cout << "Processus enfant créé (PID=" << pid
              << ") pour authentification" << std::endl;
    return true;
  }

  return false;
}

bool ProtocolHandler::RecevoirEtAfficherImage() {
  auto reponseOpt = _network.RecevoirCaractere();

  if (!reponseOpt.has_value()) {
    std::cerr << "Aucune réponse du serveur" << std::endl;
    return false;
  }

  char reponse = reponseOpt.value();

  if (reponse == 'd') {
    _display.AfficherEcranNoir();
    return true;
  }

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

  VerifierBouton();

  return true;
}

bool ProtocolHandler::ServeurAConfirme() {
  auto reponseOpt = _network.RecevoirCaractere();
  if (!reponseOpt.has_value()) {
    return false;
  }
  return (reponseOpt.value() == 'k');
}