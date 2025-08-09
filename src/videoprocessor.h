// src/videoprocessor.h (v1.7 - Thêm báo cáo min/max cho viền đen)
#ifndef VIDEOPROCESSOR_H
#define VIDEOPROCESSOR_H

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QList>
#include <QPair>
#include <atomic>
#include <limits>
#include "types.h"

// Forward-declare lớp Mat của OpenCV để tăng tốc độ biên dịch.
namespace cv {
    class Mat;
}

// Cấu trúc được cập nhật để lưu trữ cả giá trị min và max cho viền đen.
struct BorderInfo {
    // Giá trị cho một frame đơn lẻ
    int top = 0;
    int bottom = 0;
    int left = 0;
    int right = 0;

    // Giá trị min/max cho cả một phân đoạn (segment)
    int top_min = std::numeric_limits<int>::max(), top_max = 0;
    int bottom_min = std::numeric_limits<int>::max(), bottom_max = 0;
    int left_min = std::numeric_limits<int>::max(), left_max = 0;
    int right_min = std::numeric_limits<int>::max(), right_max = 0;

    // "Khóa" để xác định loại viền, ví dụ: "T", "TB", "L", "TBLR"
    QString key;

    // Hàm để cập nhật thông tin của một phân đoạn với thông tin từ một frame mới
    void updateWith(const BorderInfo& frame_info) {
        if (frame_info.top > 0) {
            top_min = std::min(top_min, frame_info.top);
            top_max = std::max(top_max, frame_info.top);
        }
        if (frame_info.bottom > 0) {
            bottom_min = std::min(bottom_min, frame_info.bottom);
            bottom_max = std::max(bottom_max, frame_info.bottom);
        }
        if (frame_info.left > 0) {
            left_min = std::min(left_min, frame_info.left);
            left_max = std::max(left_max, frame_info.left);
        }
        if (frame_info.right > 0) {
            right_min = std::min(right_min, frame_info.right);
            right_max = std::max(right_max, frame_info.right);
        }
    }
};


class VideoProcessor : public QObject
{
    Q_OBJECT

public:
    explicit VideoProcessor(QObject *parent = nullptr);

signals:
    void analysisStarted();
    void progressUpdated(int value, int max);
    void statusUpdated(const QString &status);
    void resultsReady(const QList<AnalysisResult> &results);
    void analysisFinished();
    void analysisStopped();
    void errorOccurred(const QString &error);

public slots:
    void doWork(const QString &filePath, const QVariantMap &settings);
    void requestStop();

private:
    // Các hàm phân tích lõi
    bool isBlackFrame(const cv::Mat& frame, double threshold);
    BorderInfo detectBlackBorders(const cv::Mat& frame, const QVariantMap &settings);
    QString generateBorderDetails(const BorderInfo& info, int frameWidth, int frameHeight);
    double compareHistograms(const cv::Mat& h1, const cv::Mat& h2);
    void calculateHistogram(const cv::Mat& frame, cv::Mat& hist);
    
    // Hàm tiện ích
    QString framesToTimecode(int frameCount);

    // Biến thành viên
    QString m_filePath;
    double m_fps = 0.0;
    
    // Cờ để dừng luồng một cách an toàn
    std::atomic<bool> m_stopRequested{false};

    // Các ngưỡng có thể cấu hình, được truyền từ UI
    double m_blackFrameThreshold = 5.0;
    double m_blackBorderPixelThreshold = 5.0;
};

#endif // VIDEOPROCESSOR_H
