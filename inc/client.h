/// @file client.h
/// @brief En-tête principal du client de surveillance vidéo
/// @authors Reagan Li et Gabriel Suarez Muniz
/// @date 2025/11/20
/// @note Le client se connecte au serveur Odroid-C2 pour recevoir des images en
/// temps réel. Ce fichier contient les types partagés
/// (ActionUtilisateur,ToucheClavier) et les classes centrales
/// (DisplayManager,ProtocolHandler). Les autres gestionnaires sont definis dans
/// leurs propres fichiers headers.

#include "clientAuthenticationManager.h"
#include "clientDisplayManager.h"
#include "clientImageManager.h"
#include "clientNetworkManager.h"
#include "clientResolutionManager.h"
#include <opencv2/opencv.hpp>
#include <optional>
#include <string>
#include <sys/types.h>
#include <sys/wait.h>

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