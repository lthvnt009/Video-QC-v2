// src/ffmpeg_updater.cpp (v6.8 - Sửa lỗi nhận diện phiên bản sau khi restart)
#include "ffmpeg_updater.h"
#include <QVBoxLayout>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QProgressBar>
#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QFile>
#include <QStandardPaths>
#include <QDir>
#include <QMessageBox>
#include <QProcess>
#include <QCoreApplication>
#include <QTemporaryDir>
#include <QRegularExpression>
#include <QDirIterator>

FfmpegUpdater::FfmpegUpdater(QWidget *parent) : QDialog(parent)
{
    // Cung cấp các URL cho các bản build khác nhau
    buildUrls["Full (Shared, đầy đủ, yêu cầu DLL)"] = "https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-full-shared.7z";
    buildUrls["Full (Static, đầy đủ codec)"] = "https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-full.7z";
    buildUrls["Essentials (Static, nhỏ gọn)"] = "https://www.gyan.dev/ffmpeg/builds/ffmpeg-release-essentials.7z";
    
    currentDownloadUrl = ""; 

    setupUI();
}

void FfmpegUpdater::setupUI() {
    setWindowTitle("Cập nhật FFmpeg");
    setMinimumWidth(550);

    QVBoxLayout *layout = new QVBoxLayout(this);
    QFormLayout *formLayout = new QFormLayout();

    localVersionLabel = new QLabel("Đang kiểm tra...");
    latestVersionLabel = new QLabel("Đang kiểm tra...");
    buildSelectorCombo = new QComboBox();
    buildSelectorCombo->addItems(buildUrls.keys());
    buildSelectorCombo->setToolTip("Chọn phiên bản FFmpeg bạn muốn tải về.\n- Essentials: Nhỏ gọn, đủ dùng cho hầu hết các tác vụ.\n- Full: Hỗ trợ nhiều codec và bộ lọc hơn.\n- Shared: Yêu cầu các file DLL đi kèm, nhưng có thể được chia sẻ giữa các ứng dụng.");

    statusLabel = new QLabel("Sẵn sàng.");
    progressBar = new QProgressBar();
    updateButton = new QPushButton("Tải về và Cập nhật");
    updateButton->setEnabled(false);
    closeButton = new QPushButton("Đóng");

    warningLabel = new QLabel("⚠️ <b>Cảnh báo:</b> Cập nhật có thể gây ra lỗi nếu phiên bản mới không tương thích. Hãy sao lưu các file ffmpeg của bạn trước khi tiếp tục.");
    warningLabel->setWordWrap(true);
    warningLabel->setStyleSheet("background-color: #fffbe6; border: 1px solid #ffe58f; padding: 8px; border-radius: 4px;");


    formLayout->addRow("Phiên bản hiện tại:", localVersionLabel);
    formLayout->addRow("Chọn bản build mới:", buildSelectorCombo);
    formLayout->addRow("Ngày build mới nhất:", latestVersionLabel);

    layout->addLayout(formLayout);
    layout->addWidget(warningLabel);
    layout->addWidget(statusLabel);
    layout->addWidget(progressBar);

    QHBoxLayout *buttonLayout = new QHBoxLayout();
    buttonLayout->addStretch();
    buttonLayout->addWidget(updateButton);
    buttonLayout->addWidget(closeButton);
    layout->addLayout(buttonLayout);

    connect(buildSelectorCombo, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &FfmpegUpdater::onBuildSelectionChanged);
    connect(updateButton, &QPushButton::clicked, this, &FfmpegUpdater::startDownload);
    connect(closeButton, &QPushButton::clicked, this, &FfmpegUpdater::accept);

    networkManager = new QNetworkAccessManager(this);
}

void FfmpegUpdater::checkVersionsAndStart()
{
    show();
    checkLocalVersion();
    
    int defaultIndex = buildSelectorCombo->findText("Full (Shared, đầy đủ, yêu cầu DLL)");
    if (defaultIndex != -1) {
        buildSelectorCombo->setCurrentIndex(defaultIndex);
    } else {
        onBuildSelectionChanged(0); 
    }
}

void FfmpegUpdater::onBuildSelectionChanged(int index) {
    if (index < 0) return;
    currentDownloadUrl = buildUrls.value(buildSelectorCombo->itemText(index));
    latestVersionLabel->setText("Đang kiểm tra...");
    updateButton->setEnabled(false);

    if (reply && reply->isRunning()) {
        reply->abort();
    }

    QNetworkRequest headRequest(currentDownloadUrl);
    reply = networkManager->head(headRequest);
    connect(reply, &QNetworkReply::finished, this, &FfmpegUpdater::onHeadRequestFinished);
}


void FfmpegUpdater::checkLocalVersion()
{
    QProcess ffmpeg;
    QString appDir = QCoreApplication::applicationDirPath();
    QString ffmpegPath = appDir + "/ffmpeg.exe";
    
    if (!QFile::exists(ffmpegPath)) {
       // Nếu ffmpeg.exe không có trong thư mục ứng dụng, có thể đang dùng bản từ PATH hệ thống.
       // Trong trường hợp này, không đặt thư mục làm việc và để hệ thống tự xử lý.
       ffmpegPath = "ffmpeg.exe";
    } else {
        // SỬA LỖI QUAN TRỌNG: Đặt thư mục làm việc là đường dẫn của ứng dụng.
        // Điều này đảm bảo ffmpeg.exe mới sẽ nạp các file DLL mới trong cùng thư mục,
        // thay vì có khả năng tìm thấy các file DLL cũ trong PATH của hệ thống.
        ffmpeg.setWorkingDirectory(appDir);
    }

    ffmpeg.start(ffmpegPath, {"-version"});
    ffmpeg.waitForFinished(1000);

    if (ffmpeg.exitCode() == 0) {
        QString output = ffmpeg.readAllStandardOutput();
        QRegularExpression re("ffmpeg version (n?[\\w\\.-]+)");
        QRegularExpressionMatch match = re.match(output);
        if (match.hasMatch()) {
            localVersionLabel->setText(match.captured(1));
        } else {
            localVersionLabel->setText("Không thể xác định");
        }
    } else {
        localVersionLabel->setText("Chưa cài đặt hoặc không tìm thấy");
    }
}

void FfmpegUpdater::onHeadRequestFinished()
{
    if(reply->error() == QNetworkReply::NoError) {
        if (reply->hasRawHeader("Last-Modified")) {
            latestVersionLabel->setText("Bản build ngày " + reply->rawHeader("Last-Modified"));
            updateButton->setEnabled(true);
        } else {
            latestVersionLabel->setText("Không thể xác định");
        }
    } else {
        latestVersionLabel->setText("Lỗi: " + reply->errorString());
    }
    reply->deleteLater();
    reply = nullptr;
}

void FfmpegUpdater::startDownload()
{
    statusLabel->setText("Đang tải về FFmpeg...");
    progressBar->setValue(0);
    updateButton->setEnabled(false);
    buildSelectorCombo->setEnabled(false);
    downloadTimer.start();

    QNetworkRequest request(currentDownloadUrl);
    reply = networkManager->get(request);

    QString tempPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation);
    downloadedFile = new QFile(tempPath + "/ffmpeg-latest.7z");
    if (!downloadedFile->open(QIODevice::WriteOnly)) {
        QMessageBox::critical(this, "Lỗi", "Không thể tạo file tạm.");
        delete downloadedFile;
        downloadedFile = nullptr;
        return;
    }

    connect(reply, &QNetworkReply::downloadProgress, this, &FfmpegUpdater::onDownloadProgress);
    connect(reply, &QNetworkReply::finished, this, &FfmpegUpdater::onDownloadFinished);
    connect(reply, &QNetworkReply::errorOccurred, this, &FfmpegUpdater::onDownloadError);
    connect(reply, &QNetworkReply::readyRead, this, [this](){
        if(downloadedFile) downloadedFile->write(reply->readAll());
    });
}

void FfmpegUpdater::onDownloadProgress(qint64 bytesReceived, qint64 bytesTotal)
{
    if (bytesTotal > 0) {
        progressBar->setMaximum(bytesTotal);
        progressBar->setValue(bytesReceived);

        double speed = bytesReceived * 1000.0 / downloadTimer.elapsed();
        QString unit = "B/s";
        if (speed >= 1024 * 1024) { speed /= (1024 * 1024); unit = "MB/s"; }
        else if (speed >= 1024) { speed /= 1024; unit = "KB/s"; }

        statusLabel->setText(QString("Đang tải: %1/%2 MB (%3 %4)")
            .arg(bytesReceived / (1024.0 * 1024.0), 0, 'f', 2)
            .arg(bytesTotal / (1024.0 * 1024.0), 0, 'f', 2)
            .arg(speed, 0, 'f', 2).arg(unit));
    }
}

void FfmpegUpdater::onDownloadFinished()
{
    if (!downloadedFile) return;
    downloadedFile->close();
    if (reply->error() == QNetworkReply::NoError) {
        extractFiles();
    }
    reply->deleteLater();
    reply = nullptr;
}

void FfmpegUpdater::onDownloadError(QNetworkReply::NetworkError code)
{
    Q_UNUSED(code);
    if (!downloadedFile || !reply) return;
    statusLabel->setText("Lỗi tải về: " + reply->errorString());
    downloadedFile->close();
    downloadedFile->remove();
    delete downloadedFile;
    downloadedFile = nullptr;
    updateButton->setEnabled(true);
    buildSelectorCombo->setEnabled(true);
}

void FfmpegUpdater::extractFiles()
{
    statusLabel->setText("Đang giải nén...");
    progressBar->setRange(0,0);

    QStringList args;
    QString archivePath;
    QTemporaryDir tempDir;
    QProcess sevenZip;
    QString sevenZaPath;

    if (!tempDir.isValid()) {
        QMessageBox::critical(this, "Lỗi", "Không thể tạo thư mục tạm để giải nén.");
        goto cleanup;
    }

    sevenZaPath = QCoreApplication::applicationDirPath() + "/7za.exe";
    if (!QFile::exists(sevenZaPath)) {
        QMessageBox::critical(this, "Lỗi: Thiếu file 7za.exe",
            "Không tìm thấy file <b>7za.exe</b> trong thư mục của ứng dụng.\n\n"
            "Vui lòng tải về <b>7-Zip Command Line Version</b> từ trang chủ 7-zip.org, "
            "giải nén và chép file <b>7za.exe</b> vào cùng thư mục chứa file chạy của chương trình này.");
        statusLabel->setText("Lỗi: Không tìm thấy 7za.exe");
        goto cleanup;
    }

    archivePath = downloadedFile->fileName();
    args << "x" << archivePath << QString("-o%1").arg(tempDir.path()) << "-y";
    sevenZip.start(sevenZaPath, args);
    sevenZip.waitForFinished(-1);

    if (sevenZip.exitCode() == 0) {
        QDir extractedDir(tempDir.path());
        QStringList subdirs = extractedDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        QString binPath;
        
        if (!subdirs.isEmpty()) {
            QDir potentialBinDir(extractedDir.filePath(subdirs.first() + "/bin"));
            if (potentialBinDir.exists()) {
                binPath = potentialBinDir.absolutePath();
            }
        }
        if (binPath.isEmpty()) {
             QDir potentialRootBinDir(extractedDir.filePath("bin"));
             if(potentialRootBinDir.exists()){
                binPath = potentialRootBinDir.absolutePath();
             }
        }

        if (binPath.isEmpty()) {
            QMessageBox::critical(this, "Lỗi", "Không thể tìm thấy thư mục /bin trong file FFmpeg đã tải về.");
        } else {
            QDir sourceBinDir(binPath);
            QDir destDir(QCoreApplication::applicationDirPath());

            QFileInfoList filesToCopy = sourceBinDir.entryInfoList(QDir::Files);
            int filesCopied = 0;
            for (const QFileInfo &fileInfo : filesToCopy) {
                QString destFile = destDir.filePath(fileInfo.fileName());
                if (QFile::exists(destFile)) {
                    if (!QFile::remove(destFile)) {
                         qWarning() << "Không thể xóa file cũ:" << destFile;
                         continue;
                    }
                }
                if (QFile::copy(fileInfo.absoluteFilePath(), destFile)) {
                    filesCopied++;
                } else {
                    qWarning() << "Không thể sao chép file:" << fileInfo.fileName();
                }
            }

            if (filesCopied > 0) {
                 statusLabel->setText("Thành công! Vui lòng khởi động lại ứng dụng.");
                 QMessageBox::information(this, "Cập nhật hoàn tất", 
                    QString("Đã sao chép %1 file vào thư mục ứng dụng.\n\n"
                            "<b>Vui lòng khởi động lại Video QC Tool</b> để áp dụng phiên bản mới.").arg(filesCopied));
                 updateButton->setEnabled(false);
                 updateButton->setText("Đã cập nhật");
            } else {
                 statusLabel->setText("Lỗi: Không sao chép được file nào.");
                 QMessageBox::warning(this, "Lỗi", "Không thể sao chép các file FFmpeg vào thư mục ứng dụng.");
            }
        }
    } else {
        statusLabel->setText("Lỗi giải nén. Kiểm tra lại file 7za.exe.");
        QMessageBox::critical(this, "Lỗi", "Không thể giải nén file.\nOutput: " + sevenZip.readAllStandardError());
    }

cleanup:
    if (downloadedFile) {
        downloadedFile->remove();
        delete downloadedFile;
        downloadedFile = nullptr;
    }
    progressBar->setRange(0,100);
    progressBar->setValue(100);
    if (updateButton->text() != "Đã cập nhật") {
        updateButton->setEnabled(true);
    }
    buildSelectorCombo->setEnabled(true);
}
