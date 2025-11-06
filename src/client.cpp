#include <arpa/inet.h>
#include <chrono>
#include <cstring>
#include <iomanip>
#include <iostream>
#include <netinet/in.h>
#include <opencv2/opencv.hpp>
#include <sys/socket.h>
#include <unistd.h>

constexpr int SERVER_PORT{4099};
constexpr int BUFFER_SIZE{2};
constexpr int KEY_WAIT_MS{30};
constexpr const char *WINDOW_NAME{"Surveillance vidéo"};
constexpr const char *SERVER_IP{"192.168.7.2"};


//fonctions du reseau
int CreerSocket() {
  const int sock = socket(AF_INET, SOCK_STREAM, 0);
  if (sock == -1) {
    std::cerr << "Socket creation failed" << std::endl;
  }
  return sock;
}

bool ConnecterAuServeur(int sock) {
  sockaddr_in servAddr{};
  servAddr.sin_family = AF_INET;
  servAddr.sin_port = htons(SERVER_PORT);

  if (inet_pton(AF_INET, SERVER_IP, &servAddr.sin_addr) <= 0) {
    std::cerr << "Invalid address" << std::endl;
    return false;
  }

  if (connect(sock, (sockaddr*)&servAddr, sizeof(servAddr)) < 0) {
    std::cerr << "Connection failed" << std::endl;
    return false;
  }

  std::cout << "Connected to server" << std::endl;
  return true;
}

//fonction pour la communication
bool EnvoyerCaractere(int socket, char caractere) {
  return send(socket, &caractere, 1, 0) == 1;
}

char RecevoirCaractere(int socket) {
  char buffer[BUFFER_SIZE] = {0};
  const int bytesReceived = recv(socket, buffer, 1, 0);
  if (bytesReceived <= 0) {
    return '\0';
  }
  return buffer[0];
}


//fonctions de reception de limage
bool RecevoirEntier(int socket, int& valeur) {
  return recv(socket, &valeur, sizeof(valeur), MSG_WAITALL) == sizeof(valeur);
}

bool RecevoirMetadonnees(int sock, int& rows, int& cols, int& type,
                         int& imageSize) {
  if (!RecevoirEntier(sock, rows)) {
    return false;
  }
  if (!RecevoirEntier(sock, cols)) {
    return false;
  }
  if (!RecevoirEntier(sock, type)) {
    return false;
  }
  if (!RecevoirEntier(sock, imageSize)) {
    return false;
  }
  return true;
}

bool RecevoirDonneesImage(int sock, cv::Mat& image, int imageSize) {
  char* imageData = reinterpret_cast<char*>(image.data);
  int bytesReceived{0};

  while (bytesReceived < imageSize) {
    const int result =
        recv(sock, imageData + bytesReceived, imageSize - bytesReceived, 0);
    if (result <= 0) {
      return false;
    }
    bytesReceived += result;
  }

  return true;
}

bool RecevoirImage(int sock, cv::Mat& image) {
  int rows{0};
  int cols{0};
  int type{0};
  int imageSize{0};

  if (!RecevoirMetadonnees(sock, rows, cols, type, imageSize)) {
    std::cerr << "Failed to receive image metadata" << std::endl;
    return false;
  }

  image = cv::Mat(rows, cols, type);

  if (!RecevoirDonneesImage(sock, image, imageSize)) {
    std::cerr << "Failed to receive image data" << std::endl;
    return false;
  }

  return true;
}

//intialise appel des fonctions d<affichage
void CreerFenetre() { cv::namedWindow(WINDOW_NAME, cv::WINDOW_AUTOSIZE); }

void AfficherImage(const cv::Mat& image) { cv::imshow(WINDOW_NAME, image); }

void FermerFenetres() { cv::destroyAllWindows(); }

//FOnction des caracteres et les messages a envoyer
char DeterminerMessageAEnvoyer(int key) {
  if (key == -1) {
    return 'c';
  }
  if (key == 'q' || key == 'Q') {
    return 'k';
  }
  return 'c';
}

bool TraiterReponseServeur(int sock, char messageEnvoye, cv::Mat& image) {
  const char reponse = RecevoirCaractere(sock);

  if (messageEnvoye == 'k') {
    if (reponse == 'k') {
      std::cout << "Arrêt demandé" << std::endl;
      return false;
    }
  }

  if (messageEnvoye == 'c') {
    if (reponse == 'o') {
      if (RecevoirImage(sock, image)) {
        AfficherImage(image);
        return true;
      } else {
        return false;
      }
    } else {
      return false;
    }
  }

  return true;
}

int main() {
  // Creer le socket
  const int sock = CreerSocket();
  if (sock == -1) {
    return 1;
  }

  // Connecter au serveur
  if (!ConnecterAuServeur(sock)) {
    close(sock);
    return 1;
  }

  // Creer la fenetre OpenCV
  CreerFenetre();

  // Boucle principale
  cv::Mat receivedImage{};
  bool continuer{true};

  while (continuer) {
    // Attendre entre utilisateur (30ms)
    const int key = cv::waitKey(KEY_WAIT_MS);

    // Determiner quel message envoyer
    const char message = DeterminerMessageAEnvoyer(key);

    // Envoyer  message
    if (!EnvoyerCaractere(sock, message)) {
      std::cerr << "Failed to send message" << std::endl;
      break;
    }

    // Traiter la reponse du serveur
    continuer = TraiterReponseServeur(sock, message, receivedImage);
  }

  // Nettoyage
  FermerFenetres();
  close(sock);
  std::cout << "Client terminated with exit code 0" << std::endl;
  std::cout.flush();
  return 0;
}