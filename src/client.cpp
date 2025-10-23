#include <iostream>
#include <opencv2/opencv.hpp>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <cstring>

int main() {
    // Create socket
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock == -1) {
        std::cerr << "Socket creation failed" << std::endl;
        return 1;
    }

    // Configure server address
    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(4099);
    
    // Convert IPv4 address from text to binary (use Odroid-C2 IP: 192.168.7.2)
    if (inet_pton(AF_INET, "192.168.7.2", &serv_addr.sin_addr) <= 0) {
        std::cerr << "Invalid address" << std::endl;
        close(sock);
        return 1;
    }

    // Connect to server
    if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        std::cerr << "Connection failed" << std::endl;
        close(sock);
        return 1;
    }

    std::cout << "Connected to server" << std::endl;

    // Create OpenCV window (empty for now)
    cv::namedWindow("Surveillance vidéo", cv::WINDOW_AUTOSIZE);
    cv::Mat empty_image = cv::Mat::zeros(600, 800, CV_8UC3);
    cv::imshow("Surveillance vidéo", empty_image);

    // Main loop
    char buffer[2] = {0};
    while (true) {
        // Wait 30ms for user input
        int key = cv::waitKey(30);

        char message;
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
    return 0;
}