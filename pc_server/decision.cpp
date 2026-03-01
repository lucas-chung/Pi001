#include "decision.h"
#include <algorithm>

PersonDetector::PersonDetector() {
  hog_.setSVMDetector(cv::HOGDescriptor::getDefaultPeopleDetector());
}

static cv::Rect clampRect(const cv::Rect& r, int W, int H) {
  int x = std::max(0, r.x);
  int y = std::max(0, r.y);
  int w = std::min(r.width,  W - x);
  int h = std::min(r.height, H - y);
  if (w < 0) w = 0;
  if (h < 0) h = 0;
  return cv::Rect(x, y, w, h);
}

PersonBox PersonDetector::detect(const cv::Mat& bgr) {
  PersonBox out{};
  if (bgr.empty()) return out;

  // HOG 对超大图会慢一点，做个轻量 resize（保证 demo 流畅）
  const int maxW = 640;
  cv::Mat img = bgr;
  double scale = 1.0;
  if (bgr.cols > maxW) {
    scale = static_cast<double>(maxW) / bgr.cols;
    cv::resize(bgr, img, cv::Size(), scale, scale, cv::INTER_LINEAR);
  }

  std::vector<cv::Rect> boxes;
  std::vector<double> weights;

  // 参数偏保守，避免误检太多；你可以按视频情况调
  hog_.detectMultiScale(
      img, boxes, weights,
      0,                 // hitThreshold（0 表示用默认阈值附近）
      cv::Size(8, 8),    // winStride
      cv::Size(16, 16),  // padding
      1.05,              // scale
      2.0,               // groupThreshold（越大越严格）
      false);

  if (boxes.empty()) return out;

  // 选“最可信”的一个：权重最大（weights 越大越像人）
  int best = 0;
  for (int i = 1; i < (int)boxes.size(); ++i) {
    if (weights[i] > weights[best]) best = i;
  }

  cv::Rect r = boxes[best];

  // 映射回原图坐标（如果做了 resize）
  if (scale != 1.0) {
    r.x = static_cast<int>(r.x / scale);
    r.y = static_cast<int>(r.y / scale);
    r.width  = static_cast<int>(r.width / scale);
    r.height = static_cast<int>(r.height / scale);
  }

  r = clampRect(r, bgr.cols, bgr.rows);
  if (r.width <= 0 || r.height <= 0) return out;

  out.found = 1;
  out.x = r.x; out.y = r.y; out.w = r.width; out.h = r.height;
  return out;
}