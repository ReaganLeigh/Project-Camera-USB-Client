#include <arpa/inet.h>
#include <chrono>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <netinet/in.h>
#include <opencv2/opencv.hpp>
#include <sys/socket.h>
#include <unistd.h>

constexpr int SERVER_PORT{4099};
constexpr int BUFFER_SIZE{2};
constexpr int KEY_WAIT_MS{30};
constexpr const char* WINDOW_NAME{"Surveillance vidéo"};
constexpr const char* SERVER_IP{"192.168.7.2"};
constexpr const char* IMAGE_DIRECTORY{"images"};

constexpr int RESOLUTION_COUNT{4};
constexpr int RESOLUTIONS[RESOLUTION_COUNT][2] = {
    {176, 144}, {432, 240}, {800, 600}, {960, 720}
};

// FONCTIONS RÉSEAU (LIVRABLES 1 & 2)
int CreerSocket() {
  return socket(AF_INET, SOCK_STREAM, 0);
}

bool ConnecterAuServeur(int sock) {
  sockaddr_in servAddr{};
  servAddr.sin_family = AF_INET;
  servAddr.sin_port = htons(SERVER_PORT);

  if (inet_pton(AF_INET, SERVER_IP, &servAddr.sin_addr) <= 0) return false;
  return connect(sock, (sockaddr*)&servAddr, sizeof(servAddr)) >= 0;
}

// FONCTIONS COMMUNICATION (LIVRABLES 2)
bool EnvoyerCaractere(int socket, char caractere) {
  return send(socket, &caractere, 1, 0) == 1;
}

char RecevoirCaractere(int socket) {
  char buffer[BUFFER_SIZE] = {0};
  const int bytesReceived = recv(socket, buffer, 1, 0);
  return (bytesReceived > 0) ? buffer[0] : '\0';
}

bool EnvoyerEntier(int socket, int valeur) {
  return send(socket, &valeur, sizeof(valeur), 0) == sizeof(valeur);
}

bool RecevoirEntier(int socket, int& valeur) {
  return recv(socket, &valeur, sizeof(valeur), MSG_WAITALL) == sizeof(valeur);
}

// FONCTIONS RÉCEPTION IMAGE (LIVRABLES 2)
bool RecevoirMetadonnees(int sock, int& rows, int& cols, int& type, int& imageSize) {
  if (!RecevoirEntier(sock, rows)) return false;
  if (!RecevoirEntier(sock, cols)) return false;
  if (!RecevoirEntier(sock, type)) return false;
  return RecevoirEntier(sock, imageSize);
}

bool RecevoirDonneesImage(int sock, cv::Mat& image, int imageSize) {
  char* imageData = reinterpret_cast<char*>(image.data);
  int bytesReceived{0};

  while (bytesReceived < imageSize) {
    const int result = recv(sock, imageData + bytesReceived, 
                           imageSize - bytesReceived, 0);
    if (result <= 0) return false;
    bytesReceived += result;
  }
  return true;
}

bool RecevoirImage(int sock, cv::Mat& image) {
  int rows{0};
  int cols{0};
  int type{0};
  int imageSize{0};

  if (!RecevoirMetadonnees(sock, rows, cols, type, imageSize)) return false;

  image = cv::Mat(rows, cols, type);
  return RecevoirDonneesImage(sock, image, imageSize);
}

// FONCTIONS AFFICHAGE (LIVRABLES 2)
void CreerFenetre() {
  cv::namedWindow(WINDOW_NAME, cv::WINDOW_AUTOSIZE);
}

void AfficherImage(const cv::Mat& image) {
  cv::imshow(WINDOW_NAME, image);
}

void FermerFenetres() {
  cv::destroyAllWindows();
}

// FONCTIONS GESTION IMAGES (LIVRABLES 3)
bool CreerRepertoireImages() {
  if (!std::filesystem::exists(IMAGE_DIRECTORY)) {
    return std::filesystem::create_directory(IMAGE_DIRECTORY);
  }
  return true;
}

bool ViderRepertoire() {
  try {
    for (const auto& entry : std::filesystem::directory_iterator(IMAGE_DIRECTORY)) {
      std::filesystem::remove(entry.path());
    }
    return true;
  } catch (const std::exception& e) {
    return false;
  }
}

void SauvegarderImage(const cv::Mat& image, int& compteurImages) {
  std::string filename = std::string(IMAGE_DIRECTORY) + "/image-" +
                         std::to_string(compteurImages) + ".png";
  if (cv::imwrite(filename, image)) {
    compteurImages++;
  }
}

// FONCTIONS RÉSOLUTION (LIVRABLES 3)
void AfficherMenuResolution() {
  std::cout << "\n=== Changement de Résolution ===" << std::endl;
  std::cout << "Appuyez sur une touche dans la fenêtre vidéo:" << std::endl;
  std::cout << "  0 : 176 x 144" << std::endl;
  std::cout << "  1 : 432 x 240" << std::endl;
  std::cout << "  2 : 800 x 600" << std::endl;
  std::cout << "  3 : 960 x 720" << std::endl;
}

bool EnvoyerNouvelleResolution(int sock, int choix) {
  const int width = RESOLUTIONS[choix][0];
  const int height = RESOLUTIONS[choix][1];

  if (!EnvoyerCaractere(sock, 'r')) return false;
  if (!EnvoyerEntier(sock, width)) return false;
  return EnvoyerEntier(sock, height);
}

// FONCTIONS BOUTON (LIVRABLES 3)
bool VerifierBoutonPoussoir(int sock) {
  if (!EnvoyerCaractere(sock, 'b')) return false;
  const char reponse = RecevoirCaractere(sock);
  return (reponse == 'b');
}

// FONCTIONS TRAITEMENT (LIVRABLES 2 & 3)
char DeterminerMessageAEnvoyer(int key) {
  if (key == -1) return 'c';
  if (key == 'q' || key == 'Q') return 'k';
  if (key == 'r' || key == 'R') return 'r';
  return 'c';
}

bool TraiterReponseServeur(int sock, char messageEnvoye, cv::Mat& image, int& compteurImages) {
  const char reponse = RecevoirCaractere(sock);

  if (messageEnvoye == 'k') {
    return (reponse != 'k');
  }

  if (messageEnvoye == 'c') {
    if (reponse == 'o') {
      if (RecevoirImage(sock, image)) {
        AfficherImage(image);
        if (VerifierBoutonPoussoir(sock)) {
          SauvegarderImage(image, compteurImages);
        }
        return true;
      }
    }
    return false;
  }

  if (messageEnvoye == 'r') {
    return (reponse == 'o');
  }

  return true;
}

int main() {
  if (!CreerRepertoireImages()) return 1;
  ViderRepertoire();

  const int sock = CreerSocket();
  if (sock == -1) return 1;

  if (!ConnecterAuServeur(sock)) {
    close(sock);
    return 1;
  }

  CreerFenetre();

  cv::Mat receivedImage{};
  bool continuer{true};
  int compteurImages{0};
  bool attentChoixResolution{false};

  while (continuer) {
    const int key = cv::waitKey(KEY_WAIT_MS);

    if (attentChoixResolution) {
      if (key >= '0' && key <= '3') {
        const int choix = key - '0';

        if (!EnvoyerNouvelleResolution(sock, choix)) break;

        const char reponse = RecevoirCaractere(sock);
        if (reponse == 'o') {
          ViderRepertoire();
          compteurImages = 0;
        }

        attentChoixResolution = false;
        continue;
      }

      if (!EnvoyerCaractere(sock, 'c')) break;
      continuer = TraiterReponseServeur(sock, 'c', receivedImage, compteurImages);
      continue;
    }

    char message = DeterminerMessageAEnvoyer(key);

    if (message == 'r') {
      AfficherMenuResolution();
      attentChoixResolution = true;
      continue;
    }

    if (!EnvoyerCaractere(sock, message)) break;
    continuer = TraiterReponseServeur(sock, message, receivedImage, compteurImages);
  }

  FermerFenetres();
  close(sock);
  return 0;
}