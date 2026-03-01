#include "net.h"
#include "decision.h"

#include <arpa/inet.h>
#include <csignal>
#include <iostream>
#include <netinet/in.h>
#include <unistd.h>
#include <vector>

static volatile std::sig_atomic_t g_run = 1;
static void on_sigint(int) { g_run = 0; }

int main() {
  std::signal(SIGINT, on_sigint);

  const int port = 8080;

  int listen_fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (listen_fd < 0) {
    std::cerr << "[server] socket failed\n";
    return 1;
  }

  int opt = 1;
  setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // 127.0.0.1 demo
  // 如果你要跨机器：改成 INADDR_ANY
  // addr.sin_addr.s_addr = htonl(INADDR_ANY);

  if (::bind(listen_fd, (sockaddr*)&addr, sizeof(addr)) < 0) {
    std::cerr << "[server] bind failed\n";
    ::close(listen_fd);
    return 1;
  }

  if (::listen(listen_fd, 1) < 0) {
    std::cerr << "[server] listen failed\n";
    ::close(listen_fd);
    return 1;
  }

  std::cout << "[server] listening on 127.0.0.1:" << port << "\n";

  sockaddr_in cli{};
  socklen_t clen = sizeof(cli);
  int fd = ::accept(listen_fd, (sockaddr*)&cli, &clen);
  if (fd < 0) {
    std::cerr << "[server] accept failed\n";
    ::close(listen_fd);
    return 1;
  }

  std::cout << "[server] client connected\n";

  PersonDetector detector;
  uint64_t frames = 0;

  while (g_run) {
    std::vector<uint8_t> jpeg;
    if (!recvJpegFrame(fd, jpeg)) {
      std::cerr << "[server] recv frame failed / client closed\n";
      break;
    }

    // decode JPEG
    cv::Mat raw(1, (int)jpeg.size(), CV_8UC1, jpeg.data());
    cv::Mat img = cv::imdecode(raw, cv::IMREAD_COLOR);
    if (img.empty()) {
      PersonBoxNet none{};      // 改成 Net 结构体
      none.found = 0;
      none.x = none.y = none.w = none.h = 0;
      sendPersonBox(fd, none);
      continue;
    }

    PersonBox pb = detector.detect(img);

    PersonBoxNet out{};
    out.found = pb.found;
    out.x = pb.x; out.y = pb.y; out.w = pb.w; out.h = pb.h;

    sendPersonBox(fd, out);

    if (++frames % 10 == 0) {
      if (pb.found) {
        int cx = pb.x + pb.w/2;
        int cy = pb.y + pb.h/2;
        std::cout << "[server] frames=" << frames
                  << " person_bbox=(" << pb.x << "," << pb.y << "," << pb.w << "," << pb.h << ")"
                  << " center=(" << cx << "," << cy << ")"
                  << " img=" << img.cols << "x" << img.rows
                  << "\n";
      } else {
        std::cout << "[server] frames=" << frames << " person=NOT_FOUND\n";
      }
    }
  }

  ::close(fd);
  ::close(listen_fd);
  std::cout << "[server] exit\n";
  return 0;
}