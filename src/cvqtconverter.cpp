// ============================================================
// OpenCV ↔ Qt 图像转换实现
// 核心：通道序 BGR ↔ RGB + 连续内存 + 深拷贝
// ============================================================
#include "cvqtconverter.h"

#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>

#include <QImage>

QImage CvQtConverter::matToQImage(const cv::Mat &mat)
{
    if (mat.empty()) {
        return QImage();
    }

    // ========== 灰度图 (单通道) ==========
    if (mat.type() == CV_8UC1) {
        // 深拷贝构造 QImage：指定字节数 mat.step 保证行对齐正确
        QImage image(mat.data, mat.cols, mat.rows,
                     static_cast<int>(mat.step), QImage::Format_Grayscale8);
        return image.copy();   // 【关键】copy() 深拷贝，脱离 cv::Mat 生命周期
    }

    // ========== 彩色图 (3 通道 BGR) ==========
    if (mat.type() == CV_8UC3) {
        cv::Mat rgb;
        cv::cvtColor(mat, rgb, cv::COLOR_BGR2RGB);   // BGR → RGB 通道序转换

        QImage image(rgb.data, rgb.cols, rgb.rows,
                     static_cast<int>(rgb.step), QImage::Format_RGB888);
        return image.copy();   // 【关键】深拷贝，否则 rgb 析构后 QImage 成悬空指针
    }

    // ========== 4 通道 BGRA ==========
    if (mat.type() == CV_8UC4) {
        cv::Mat rgba;
        cv::cvtColor(mat, rgba, cv::COLOR_BGRA2RGBA);
        QImage image(rgba.data, rgba.cols, rgba.rows,
                     static_cast<int>(rgba.step), QImage::Format_RGBA8888);
        return image.copy();
    }

    // ========== 其他类型：先统一转成 8U 3通道 ==========
    cv::Mat converted;
    if (mat.depth() == CV_8U) {
        converted = mat.clone();
    } else {
        // 归一化到 0-255 再转 8U（比如 float 深度图）
        cv::normalize(mat, converted, 0, 255, cv::NORM_MINMAX, CV_8U);
    }
    if (converted.channels() == 1) {
        cv::cvtColor(converted, converted, cv::COLOR_GRAY2BGR);
    }
    cv::cvtColor(converted, converted, cv::COLOR_BGR2RGB);
    QImage image(converted.data, converted.cols, converted.rows,
                 static_cast<int>(converted.step), QImage::Format_RGB888);
    return image.copy();
}

cv::Mat CvQtConverter::qImageToMat(const QImage &image)
{
    if (image.isNull()) {
        return cv::Mat();
    }

    // 统一转成 RGB888 三通道（处理 ARGB/索引色等各种格式）
    QImage rgb = image.convertToFormat(QImage::Format_RGB888);

    // 深拷贝构造 cv::Mat：QImage 内部行对齐可能与 cv::Mat 不同，必须传 step
    cv::Mat mat(rgb.height(), rgb.width(), CV_8UC3,
                const_cast<uchar *>(rgb.bits()),
                static_cast<size_t>(rgb.bytesPerLine()));

    return mat.clone();   // 【关键】深拷贝，脱离 QImage 生命周期 + RGB→BGR 前先独立
}
