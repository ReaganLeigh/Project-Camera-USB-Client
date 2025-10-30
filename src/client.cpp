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

bool recevoirImage(int sock, cv::Mat &image) {
  // Recevoir les metadonnees
  int rows{0};
  int cols{0};
  int type{0};
  int imageSize{0};

  // Reception rows
  if (recv(sock, &rows, sizeof(rows), MSG_WAITALL) != sizeof(rows)) {
    return false;
  }

  // Reception cols
  if (recv(sock, &cols, sizeof(cols), MSG_WAITALL) != sizeof(cols)) {
    return false;
  }

  // Reception type
  if (recv(sock, &type, sizeof(type), MSG_WAITALL) != sizeof(type)) {
    return false;
  }

  // Reception imageSize
  if (recv(sock, &imageSize, sizeof(imageSize), MSG_WAITALL) !=
      sizeof(imageSize)) {
    return false;
  }

  // Creer la matrice pour l'image
  image = cv::Mat(rows, cols, type);

  // Recevoir les donnees de l'image
  int bytesReceived{0};
  char *imageData = reinterpret_cast<char *>(image.data);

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

int main() {
  // Creation du socket
  int sock = socket(AF_INET, SOCK_STREAM, 0);
  if (sock == -1) {
    std::cerr << "Socket creation failed" << std::endl;
    return 1;
  }

  // Configurer l adresse du serveur
  sockaddr_in servAddr{};
  servAddr.sin_family = AF_INET;
  servAddr.sin_port = htons(SERVER_PORT);

  // Convertir des adresses IPv4 de fichier texte en binaire
  if (inet_pton(AF_INET, SERVER_IP, &servAddr.sin_addr) <= 0) {
    std::cerr << "Invalid address" << std::endl;
    close(sock);
    return 1;
  }

  // Connection au serveur
  if (connect(sock, (sockaddr *)&servAddr, sizeof(servAddr)) < 0) {
    std::cerr << "Connection failed" << std::endl;
    close(sock);
    return 1;
  }

  std::cout << "Connected to server" << std::endl;

  // Creation d une fenetre OpenCV
  cv::namedWindow(WINDOW_NAME, cv::WINDOW_AUTOSIZE);

  char buffer[BUFFER_SIZE] = {0};
  cv::Mat receivedImage{};

  while (true) {
    std::cout << "Boucle exécutée" << std::endl;

    // Attente de l entree de l utilisateur
    const int key = cv::waitKey(KEY_WAIT_MS);
    char message{};

    if (key == -1) {
      // Envoie de c si rien appuye
      message = 'c';
    } else if (key == 'q' || key == 'Q') {
      // Utilisateur a appuyer sur q, donc k retourne
      message = 'k';
      send(sock, &message, 1, 0);

      // Attente de la reponse du serveur
      recv(sock, buffer, 1, 0);
      if (buffer[0] == 'k') {
        std::cout << "Arrêt demandé" << std::endl;
        break;
      }
    } else {
      message = 'c';
    }

    if (message == 'c') {
      // Envoyer le message 'c'
      send(sock, &message, 1, 0);

      // Attente de la reponse du serveur
      recv(sock, buffer, 1, 0);

      if (buffer[0] == 'o') {
        // Le serveur va envoyer une image
        std::cout << "Receiving image..." << std::endl;

        if (recevoirImage(sock, receivedImage)) {
          // Afficher l'image reçue
          cv::imshow(WINDOW_NAME, receivedImage);
          std::cout << "Image received and displayed" << std::endl;
        } else {
          std::cerr << "Failed to receive image" << std::endl;
          break;
        }
      } else {
        break;
      }
    }
  }

  // Nettoyer
  cv::destroyAllWindows();
  close(sock);
  std::cout << "Client terminated with exit code 0" << std::endl;
  std::cout.flush();
  return 0;
}