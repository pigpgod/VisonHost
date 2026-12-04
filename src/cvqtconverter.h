// ============================================================
// OpenCV ↔ Qt 图像桥接工具 —— 阶段 4
// 【核心知识点】cv::Mat 与 QImage 的内存布局差异与转换
//   cv::Mat  默认 BGR 通道序，行对齐按 4/8 字节
//   QImage   常见 Format_RGB888 是 RGB 通道序
//   转换必须：① 通道序 BGR→RGB  ② 保证连续内存  ③ 深拷贝避免悬空指针
// ============================================================
#ifndef CVQTCONVERTER_H
#define CVQTCONVERTER_H

#include <QImage>

// qImageToMat 按值返回 cv::Mat，必须用完整类型；只 include core.hpp 保持轻量
#include <opencv2/core.hpp>

class CvQtConverter
{
public:
    // cv::Mat → QImage（深拷贝，返回的 QImage 独立持有像素数据）
    static QImage matToQImage(const cv::Mat &mat);

    // QImage → cv::Mat（深拷贝，cv::Mat 独立持有像素数据）
    static cv::Mat qImageToMat(const QImage &image);
};

#endif // CVQTCONVERTER_H
