// ============================================================
// 图像处理流水线 —— 阶段 5 核心
// 【架构设计】算法层完全独立于 UI：
//   • 输入：cv::Mat + ProcessParams（纯数据结构）
//   • 输出：cv::Mat + ProcessResult（统计信息）
//   • 不认识任何 Qt 控件，可单独单元测试、可在任意线程调用
// 这是上位机"算法与界面解耦"的标准分层，行业通用实践。
// ============================================================
#ifndef IMAGEPIPELINE_H
#define IMAGEPIPELINE_H

#include <opencv2/core.hpp>
#include <QString>
#include <vector>

// ---------- 处理模式 ----------
enum class ProcessMode {
    Original,     // 原图
    Grayscale,    // 灰度
    Blur,         // 滤波
    Binary,       // 二值化
    Morphology,   // 形态学
    Edges,        // Canny 边缘
    Contours      // 轮廓检测（ Demo 目标：找出画面中的物体）
};

// ---------- 滤波类型 ----------
enum class BlurType { None, Gaussian, Median, Bilateral };

// ---------- 形态学操作 ----------
enum class MorphType { None, Erode, Dilate, Open, Close };

// ---------- 参数结构（值传递，线程安全）----------
struct ProcessParams
{
    ProcessMode mode       = ProcessMode::Grayscale;
    BlurType    blurType   = BlurType::Gaussian;
    int         blurKernel = 5;       // 奇数，3/5/7...
    int         threshold  = 128;     // 二值化阈值
    bool        useOtsu    = false;   // OTSU 自动阈值
    MorphType   morphType  = MorphType::None;
    int         morphKernel = 3;
    int         cannyLow   = 50;
    int         cannyHigh  = 150;
    int         minArea    = 500;     // 轮廓最小面积过滤
};

// ---------- 处理结果（统计信息）----------
struct ProcessResult
{
    bool   success   = false;
    double costMs    = 0.0;           // 处理耗时
    int    contourCount = 0;         // 检测到的轮廓数
    std::vector<double> areas;       // 各轮廓面积
    QString message;                  // 结果描述
};

class ImagePipeline
{
public:
    // 【核心接口】纯函数式：输入图 + 参数 → 输出图 + 统计
    static ProcessResult process(const cv::Mat &input,
                                 const ProcessParams &params,
                                 cv::Mat &output);

private:
    static void applyBlur(const cv::Mat &src, cv::Mat &dst, const ProcessParams &p);
    static void applyMorphology(const cv::Mat &src, cv::Mat &dst, const ProcessParams &p);
    static int  odd(int value);       // 保证核大小是奇数（OpenCV 要求）
};

#endif // IMAGEPIPELINE_H
