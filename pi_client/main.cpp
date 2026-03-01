#include "../pc_server/net.h"
#include "watchdog.h"
#include "pid.h"
#include "gpio_stub.h"

#include <arpa/inet.h>
#include <atomic>
#include <chrono>
#include <csignal>
#include <iostream>
#include <opencv2/opencv.hpp>
#include <thread>
#include <unistd.h>
#include <vector>
#include <algorithm>

static std::atomic<bool> g_run{true};
static void on_sigint(int) { g_run = false; }

static uint64_t now_ms() {
  using namespace std::chrono;
  return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

static double clamp(double x, double lo, double hi) {
  return std::max(lo, std::min(hi, x));
}

// Client->Server: [u32_be len][jpeg bytes]
static void sendJpegFrame(int fd, const std::vector<uint8_t>& jpeg) {
  uint32_t len = static_cast<uint32_t>(jpeg.size());
  uint32_t nlen = htonl(len);
  sendAll(fd, &nlen, sizeof(nlen));
  sendAll(fd, jpeg.data(), jpeg.size());
}

int main() {
  std::signal(SIGINT, on_sigint);

  // ===== connect server =====
  const char* server_ip = "127.0.0.1";
  const int port = 8080;

  int fd = ::socket(AF_INET, SOCK_STREAM, 0);
  if (fd < 0) { std::cerr << "[client] socket failed\n"; return 1; }

  sockaddr_in addr{};
  addr.sin_family = AF_INET;
  addr.sin_port = htons(port);
  if (::inet_pton(AF_INET, server_ip, &addr.sin_addr) != 1) {
    std::cerr << "[client] inet_pton failed\n";
    ::close(fd);
    return 1;
  }
  if (::connect(fd, (sockaddr*)&addr, sizeof(addr)) < 0) {
    std::cerr << "[client] connect failed\n";
    ::close(fd);
    return 1;
  }
  std::cout << "[client] connected to " << server_ip << ":" << port << "\n";

  // ===== video input (demo) =====
  cv::VideoCapture cap("../test.mp4"); // run from build/
  if (!cap.isOpened()) {
    std::cerr << "[client] cannot open ../test.mp4\n";
    ::close(fd);
    return 1;
  }
  cap.set(cv::CAP_PROP_BUFFERSIZE, 1);

  // ===== watchdog =====
  Watchdog wd(5000);
  wd.kick(now_ms());

  std::thread wdt([&]{
    bool stopped = false;
    while (g_run) {
      if (wd.timeout(now_ms())) {
        if (!stopped) {
          std::cout << "[client][watchdog] timeout -> STOP\n";
          stopped = true;
        }
      } else {
        stopped = false;
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
  });

  // ===== controller (PD: ki=0) =====
  PID pid(/*kp=*/0.80, /*ki=*/0.00, /*kd=*/0.12);

  uint64_t frames = 0;
  uint64_t last_ms = now_ms();

  while (g_run) {
    cv::Mat frame;
    if (!cap.read(frame) || frame.empty()) {
      std::cout << "[client] video ended, rewind\n";
      cap.set(cv::CAP_PROP_POS_FRAMES, 0);
      std::this_thread::sleep_for(std::chrono::milliseconds(10));
      continue;
    }

    // JPEG encode
    std::vector<uint8_t> jpeg;
    std::vector<int> params{cv::IMWRITE_JPEG_QUALITY, 60};
    cv::imencode(".jpg", frame, jpeg, params);

    try {
      // Send frame
      sendJpegFrame(fd, jpeg);

      // Recv detection result from server
      PersonBoxNet pb = recvPersonBox(fd);
      wd.kick(now_ms());

      // dt
      uint64_t t = now_ms();
      double dt = (t - last_ms) / 1000.0;
      last_ms = t;

      const int W = frame.cols;
      const int cx = W / 2;

      double base = 0.45;
      double u = 0.0;

      // compute center from bbox
      int px = 0, py = 0;
      if (pb.found && pb.w > 0 && pb.h > 0) {
        px = pb.x + pb.w / 2;
        py = pb.y + pb.h / 2;
      }

      if (pb.found == 0 || pb.w <= 0 || pb.h <= 0) {
        // no detection => stop + reset
        base = 0.0;
        pid.reset();
      } else {
        // normalized horizontal error [-1,1]
        double e = (static_cast<double>(px) - cx) / static_cast<double>(cx);
        e = clamp(e, -1.0, 1.0);
        u = pid.update(e, dt);
      }

      MotorCmd cmd = DriveSim(u, base, 0.35);

      // Print every 10 frames
      if (++frames % 10 == 0) {
        if (pb.found) {
          std::cout << "[client] frame=" << frame.cols << "x" << frame.rows
                    << " person_bbox=(" << pb.x << "," << pb.y << "," << pb.w << "," << pb.h << ")"
                    << " center=(" << px << "," << py << ")"
                    << " u=" << u
                    << " motor(L=" << cmd.left_pwm << ",R=" << cmd.right_pwm << ")"
                    << " action=" << cmd.tag
                    << "\n";
        } else {
          std::cout << "[client] frame=" << frame.cols << "x" << frame.rows
                    << " person=NOT_FOUND"
                    << " action=STOP\n";
        }
      }
    } catch (const std::exception& e) {
      std::cerr << "[client] net error: " << e.what() << "\n";
      break;
    }
  }

  g_run = false;
  ::close(fd);
  cap.release();
  if (wdt.joinable()) wdt.join();
  std::cout << "[client] exit\n";
  return 0;
}