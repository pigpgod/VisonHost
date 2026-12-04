// ============================================================
// 图像处理流水线实现 —— 四层算法按模式组合
// ============================================================
#include "imagepipeline.h"

#include <opencv2/imgproc.hpp>
#include <QElapsedTimer>

int ImagePipeline::odd(int value)
{
    // OpenCV 高斯/中值滤波的核必须是正奇数
    if (value < 1) return 1;
    return (value % 2 == 1) ? value : value + 1;
}

void ImagePipeline::applyBlur(const cv::Mat &src, cv::Mat &dst, const ProcessParams &p)
{
    int k = odd(p.blurKernel);
    switch (p.blurType) {
    case BlurType::Gaussian:
        cv::GaussianBlur(src, dst, cv::Size(k, k), 0);
        break;
    case BlurType::Median:
        cv::medianBlur(src, dst, k);
        break;
    case BlurType::Bilateral:
        cv::bilateralFilter(src, dst, k, k * 2.0, k / 2.0);
        break;
    case BlurType::None:
    default:
        src.copyTo(dst);
        break;
    }
}

void ImagePipeline::applyMorphology(const cv::Mat &src, cv::Mat &dst, const ProcessParams &p)
{
    int k = odd(p.morphKernel);
    cv::Mat kernel = cv::getStructuringElement(cv::MORPH_ELLIPSE, cv::Size(k, k));
    switch (p.morphType) {
    case MorphType::Erode:
        cv::erode(src, dst, kernel);
        break;
    case MorphType::Dilate:
        cv::dilate(src, dst, kernel);
        break;
    case MorphType::Open:
        cv::morphologyEx(src, dst, cv::MORPH_OPEN, kernel);
        break;
    case MorphType::Close:
        cv::morphologyEx(src, dst, cv::MORPH_CLOSE, kernel);
        break;
    case MorphType::None:
    default:
        src.copyTo(dst);
        break;
    }
}

ProcessResult ImagePipeline::process(const cv::Mat &input,
                                     const ProcessParams &params,
                                     cv::Mat &output)
{
    ProcessResult result;
    if (input.empty()) {
        result.message = QStringLiteral("输入图像为空");
        return result;
    }

    // 【耗时统计】QElapsedTimer 高精度计时
    QElapsedTimer timer;
    timer.start();

    // ---------- ① 统一转灰度（多数算法的基础）----------
    cv::Mat gray;
    if (input.channels() == 3) {
        cv::cvtColor(input, gray, cv::COLOR_BGR2GRAY);
    } else {
        input.copyTo(gray);
    }

    // ---------- ② 滤波去噪 ----------
    cv::Mat filtered;
    applyBlur(gray, filtered, params);

    // ---------- ③ 按模式分支处理 ----------
    switch (params.mode) {
    case ProcessMode::Original:
        input.copyTo(output);
        result.message = QStringLiteral("原图");
        break;

    case ProcessMode::Grayscale:
        gray.copyTo(output);
        result.message = QStringLiteral("灰度化");
        break;

    case ProcessMode::Blur:
        filtered.copyTo(output);
        result.message = QStringLiteral("滤波去噪");
        break;

    case ProcessMode::Binary: {
        if (params.useOtsu) {
            // OTSU：自动找最佳阈值，适合光照变化场景
            cv::threshold(filtered, output, 0, 255,
                          cv::THRESH_BINARY | cv::THRESH_OTSU);
            result.message = QStringLiteral("二值化(OTSU自动)");
        } else {
            cv::threshold(filtered, output, params.threshold, 255,
                          cv::THRESH_BINARY);
            result.message = QStringLiteral("二值化(阈值=%1)").arg(params.threshold);
        }
        break;
    }

    case ProcessMode::Morphology: {
        cv::Mat binary;
        if (params.useOtsu) {
            cv::threshold(filtered, binary, 0, 255,
                          cv::THRESH_BINARY | cv::THRESH_OTSU);
        } else {
            cv::threshold(filtered, binary, params.threshold, 255, cv::THRESH_BINARY);
        }
        applyMorphology(binary, output, params);
        result.message = QStringLiteral("形态学处理");
        break;
    }

    case ProcessMode::Edges: {
        // Canny 前先高斯降噪，效果好很多
        cv::Mat denoised;
        cv::GaussianBlur(filtered, denoised, cv::Size(3, 3), 0);
        cv::Canny(denoised, output, params.cannyLow, params.cannyHigh);
        result.message = QStringLiteral("Canny边缘(低=%1 高=%2)")
                         .arg(params.cannyLow).arg(params.cannyHigh);
        break;
    }

    case ProcessMode::Contours: {
        // 完整检测流水线：灰度 → 滤波 → OTSU二值化 → 闭运算 → 找轮廓
        cv::Mat binary;
        int threshold = params.useOtsu
            ? cv::threshold(filtered, binary, 0, 255, cv::THRESH_BINARY | cv::THRESH_OTSU)
            : (cv::threshold(filtered, binary, params.threshold, 255, cv::THRESH_BINARY), params.threshold);

        // 闭运算：填补目标内部小孔，让轮廓更完整
        cv::Mat kernel = cv::getStructuringElement(
            cv::MORPH_ELLIPSE, cv::Size(odd(params.morphKernel), odd(params.morphKernel)));
        cv::morphologyEx(binary, binary, cv::MORPH_CLOSE, kernel);

        // 画回原图（彩色）
        input.copyTo(output);

        std::vector<std::vector<cv::Point>> contours;
        cv::findContours(binary, contours, cv::RETR_EXTERNAL, cv::CHAIN_APPROX_SIMPLE);

        for (const auto &contour : contours) {
            double area = cv::contourArea(contour);
            if (area < params.minArea) continue;   // 过滤小噪点

            cv::Rect box = cv::boundingRect(contour);
            // 绿色框标注目标
            cv::rectangle(output, box, cv::Scalar(0, 255, 0), 2);
            // 标注面积
            cv::putText(output,
                        cv::format("A=%.0f", area),
                        cv::Point(box.x, box.y - 6),
                        cv::FONT_HERSHEY_SIMPLEX, 0.5,
                        cv::Scalar(0, 255, 0), 1);

            result.areas.push_back(area);
        }
        result.contourCount = static_cast<int>(result.areas.size());
        result.message = QStringLiteral("检测到 %1 个目标 (阈值=%2)")
                         .arg(result.contourCount).arg(threshold);
        break;
    }
    }

    result.costMs = timer.elapsed();
    result.success = true;
    return result;
}
