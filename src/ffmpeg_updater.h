// src/ffmpeg_updater.h (v6.2 - Upgraded)
#ifndef FFMPEG_UPDATER_H
#define FFMPEG_UPDATER_H

#include <QDialog>
#include <QNetworkReply>
#include <QElapsedTimer>
#include <QMap>

// Forward declarations
class QProgressBar;
class QLabel;
class QPushButton;
class QNetworkAccessManager;
class QFile;
class QComboBox;

class FfmpegUpdater : public QDialog
{
    Q_OBJECT

public:
    explicit FfmpegUpdater(QWidget *parent = nullptr);
    void checkVersionsAndStart();

private slots:
    void onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal);
    void onDownloadFinished();
    void onDownloadError(QNetworkReply::NetworkError code);
    void onHeadRequestFinished();
    void startDownload();
    void onBuildSelectionChanged(int index);

private:
    void setupUI();
    void extractFiles();
    void checkLocalVersion();

    // UI Elements
    QLabel *localVersionLabel;
    QLabel *latestVersionLabel;
    QLabel *statusLabel;
    QProgressBar *progressBar;
    QPushButton *updateButton;
    QPushButton *closeButton;
    QComboBox *buildSelectorCombo; // Mới: ComboBox để chọn bản build
    QLabel *warningLabel; // Mới: Nhãn để cảnh báo rủi ro

    // Network & File Elements
    QNetworkAccessManager *networkManager;
    QNetworkReply *reply = nullptr;
    QFile *downloadedFile = nullptr;
    QElapsedTimer downloadTimer;

    // Build URLs
    QMap<QString, QString> buildUrls;
    QString currentDownloadUrl;
};

#endif // FFMPEG_UPDATER_H
