#include "net.h"
#include <arpa/inet.h>
#include <errno.h>
#include <stdexcept>
#include <unistd.h>

void sendAll(int fd, const void* data, size_t len) {
  const uint8_t* p = reinterpret_cast<const uint8_t*>(data);
  size_t sent = 0;
  while (sent < len) {
    ssize_t n = ::send(fd, p + sent, len - sent, 0);
    if (n <= 0) {
      if (errno == EINTR) continue;
      throw std::runtime_error("sendAll failed");
    }
    sent += static_cast<size_t>(n);
  }
}

void recvAll(int fd, void* data, size_t len) {
  uint8_t* p = reinterpret_cast<uint8_t*>(data);
  size_t recvd = 0;
  while (recvd < len) {
    ssize_t n = ::recv(fd, p + recvd, len - recvd, 0);
    if (n == 0) throw std::runtime_error("peer closed");
    if (n < 0) {
      if (errno == EINTR) continue;
      throw std::runtime_error("recvAll failed");
    }
    recvd += static_cast<size_t>(n);
  }
}

bool recvJpegFrame(int fd, std::vector<uint8_t>& jpeg) {
  uint32_t nlen = 0;
  try {
    recvAll(fd, &nlen, sizeof(nlen));
  } catch (...) {
    return false;
  }

  uint32_t len = ntohl(nlen);
  if (len == 0 || len > 10 * 1024 * 1024) return false;

  jpeg.resize(len);
  try {
    recvAll(fd, jpeg.data(), len);
  } catch (...) {
    return false;
  }
  return true;
}

void sendPersonBox(int fd, const PersonBoxNet& b) {
  int32_t buf[5];
  buf[0] = htonl(b.found);
  buf[1] = htonl(b.x);
  buf[2] = htonl(b.y);
  buf[3] = htonl(b.w);
  buf[4] = htonl(b.h);
  sendAll(fd, buf, sizeof(buf));
}

PersonBoxNet recvPersonBox(int fd) {
  int32_t buf[5] = {0,0,0,0,0};
  recvAll(fd, buf, sizeof(buf));
  PersonBoxNet b;
  b.found = ntohl(buf[0]);
  b.x     = ntohl(buf[1]);
  b.y     = ntohl(buf[2]);
  b.w     = ntohl(buf[3]);
  b.h     = ntohl(buf[4]);
  return b;
}