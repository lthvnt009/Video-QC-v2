// src/types.h (v6.0)
#ifndef TYPES_H
#define TYPES_H

#include <QString>
#include <QMetaType>

// Cấu trúc để lưu trữ kết quả phân tích
struct AnalysisResult {
    QString timecode;
    QString duration;
    QString errorType;
    QString details;
    int startFrame = 0;
};
Q_DECLARE_METATYPE(AnalysisResult)

#endif // TYPES_H
