#pragma once
#include <opencv2/opencv.hpp>
#include <cstdint>

struct PersonBox {
  int32_t found{0};
  int32_t x{0}, y{0}, w{0}, h{0};
};

class PersonDetector {
public:
  PersonDetector();
  PersonBox detect(const cv::Mat& bgr);

private:
  cv::HOGDescriptor hog_;
};