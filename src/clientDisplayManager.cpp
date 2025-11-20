#include "client.h"
#include <arpa/inet.h>
#include <cstring>
#include <filesystem>
#include <iostream>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

DisplayManager::DisplayManager() : _fenetreCreee{false} {}

DisplayManager::~DisplayManager() {
  if (_fenetreCreee) {
    cv::destroyAllWindows();
  }
}

void DisplayManager::CreerFenetre() {
  cv::namedWindow(WINDOW_NAME, cv::WINDOW_AUTOSIZE);
  _fenetreCreee = true;
}

void DisplayManager::AfficherImage(const cv::Mat &image) const {
  cv::imshow(WINDOW_NAME, image);
}

int DisplayManager::AttendreTouche() const { return cv::waitKey(KEY_WAIT_MS); }

void DisplayManager::MontrerLaPhoto(const cv::Mat &image) const {
  AfficherImage(image);
}

void DisplayManager::AfficherEcranNoir() const {
  cv::Mat ecranNoir = cv::Mat::zeros(480, 640, CV_8UC3);
  cv::putText(ecranNoir, "Lumiere insuffisante", cv::Point(150, 240),
              cv::FONT_HERSHEY_SIMPLEX, 1.0, cv::Scalar(255, 255, 255), 2);
  AfficherImage(ecranNoir);
}

ToucheClavier DisplayManager::EcouterClavier() const {
  int code = AttendreTouche();
  return ToucheClavier::Interpreter(code);
}