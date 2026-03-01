#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

// reliable IO
void sendAll(int fd, const void* data, size_t len);
void recvAll(int fd, void* data, size_t len);

// Client->Server: [u32_be len][jpeg bytes]
bool recvJpegFrame(int fd, std::vector<uint8_t>& jpeg);

// ===== Network payload (Server->Client) =====
// [i32_be found][i32_be x][i32_be y][i32_be w][i32_be h]
struct PersonBoxNet {
  int32_t found{0};
  int32_t x{0}, y{0}, w{0}, h{0};
};

void sendPersonBox(int fd, const PersonBoxNet& b);
PersonBoxNet recvPersonBox(int fd);