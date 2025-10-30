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
constexpr int WINDOW_WIDTH{800};
constexpr int WINDOW_HEIGHT{600};
constexpr int KEY_WAIT_MS{30};
constexpr const char* WINDOW_NAME{"Surveillance vidéo"};
constexpr const char* SERVER_IP{"192.168.7.2"};

void AfficherTimestamp() {
  const auto maintenant = std::chrono::system_clock::now();
  const auto temps = std::chrono::system_clock::to_time_t(maintenant);
  const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                      maintenant.time_since_epoch()) %
                  1000;

  std::cout << "[" << std::put_time(std::localtime(&temps), "%H:%M:%S") << "."
            << std::setfill('0') << std::setw(3) << ms.count() << "] "
            << "Boucle exécutée" << std::endl;
}

int main() {
  // Create socket
  int sock = socket(AF_INET, SOCK_STREAM, 0);
  if (sock == -1) {
    std::cerr << "Socket creation failed" << std::endl;
    return 1;
  }

  // Configure server address
  sockaddr_in servAddr{};
  servAddr.sin_family = AF_INET;
  servAddr.sin_port = htons(SERVER_PORT);

  // Convert IPv4 address from text to binary
  if (inet_pton(AF_INET, SERVER_IP, &servAddr.sin_addr) <= 0) {
    std::cerr << "Invalid address" << std::endl;
    close(sock);
    return 1;
  }

  // Connect to server
  if (connect(sock, (sockaddr *)&servAddr, sizeof(servAddr)) < 0) {
    std::cerr << "Connection failed" << std::endl;
    close(sock);
    return 1;
  }

  std::cout << "Connected to server" << std::endl;

  // Create OpenCV window
  cv::namedWindow(WINDOW_NAME, cv::WINDOW_AUTOSIZE);
  cv::Mat emptyImage = cv::Mat::zeros(WINDOW_HEIGHT, WINDOW_WIDTH, CV_8UC3);

  // Main loop
  char buffer[BUFFER_SIZE] = {0};
  while (true) {
    // Afficher le timestamp à chaque itération
    AfficherTimestamp();

    // Display the window every iteration to keep it visible
    cv::imshow(WINDOW_NAME, emptyImage);

    // Wait for user input
    const int key = cv::waitKey(KEY_WAIT_MS);
    char message{};

    if (key == -1) {
      // No key pressed, send 'c' to continue
      message = 'c';
    } else if (key == 'q' || key == 'Q') {
      // User pressed 'q', send 'k' to kill
      message = 'k';
      send(sock, &message, 1, 0);

      // Wait for server response
      recv(sock, buffer, 1, 0);
      if (buffer[0] == 'k') {
        std::cout << "Arrêt demandé" << std::endl;
        break;
      }
    } else {
      // Any other key, ignore and send 'c'
      message = 'c';
    }

    if (message == 'c') {
      send(sock, &message, 1, 0);

      // Wait for server response
      recv(sock, buffer, 1, 0);
      if (buffer[0] != 'o') {
        break;
      }
    }
  }

  // Clean up
  cv::destroyAllWindows();
  close(sock);
  std::cout << "Client terminated with exit code 0" << std::endl;
  std::cout.flush();
  return 0;
}