// src/videowidget.h (v2.1 - Tinh chỉnh UI)
#ifndef VIDEOWIDGET_H
#define VIDEOWIDGET_H

#include <QWidget>
#include <QThread>
#include <QStandardItemModel>
#include "types.h"

// Forward declarations
class QSplitter;
class QTreeView;
class QCheckBox;
class QLineEdit;
class QPushButton;
class QProgressBar;
class QLabel;
class QSlider;
class VideoProcessor;
class QShowEvent;
class QDragEnterEvent;
class QDropEvent;
class QStackedWidget; // Forward-declare QStackedWidget

class VideoWidget : public QWidget
{
    Q_OBJECT

public:
    explicit VideoWidget(QWidget *parent = nullptr);
    ~VideoWidget();

signals:
    void startAnalysis(const QString &filePath, const QVariantMap &settings);
    void stopAnalysisRequested();

public slots:
    void openFile(const QString &path);

protected:
    void showEvent(QShowEvent *event) override;
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private slots:
    void handleAnalysisStarted();
    void updateStatus(const QString &status);
    void updateProgress(int value, int max);
    void handleResults(const QList<AnalysisResult> &results);
    void handleAnalysisFinished();
    void handleAnalysisStopped();
    void handleError(const QString &error);
    void onSelectFileClicked();
    void onAnalyzeClicked();
    void onStopClicked();
    void onTreeViewDoubleClicked(const QModelIndex &index);
    void onExportTxt();
    void onCopyToClipboard();
    void onSettingsClicked();
    void onJumpToTimecodeClicked();
    void onSplitterMoved(int pos, int index);

private:
    void setupUI();
    void setupConnections();
    void loadSettings();
    void saveSettings();
    void openSettingsDialog();
    void checkTimecodeVisibility();

    // UI Elements
    QLineEdit *videoPathEdit;
    QCheckBox *detectBlackFramesCheck, *detectBlackBordersCheck, *detectOrphanFramesCheck;
    QLineEdit *borderTopEdit, *borderBottomEdit, *borderLeftEdit, *borderRightEdit;
    QLineEdit *orphanFrameThreshEdit;
    QPushButton *analyzeButton, *stopButton, *exportTxtButton, *copyButton, *settingsButton;
    QStackedWidget *analysisButtonStack; // Widget để chứa 2 nút Start/Stop
    QTreeView *resultsTreeView;
    QStandardItemModel *resultsModel;
    QProgressBar *progressBar;
    QLabel *statusLabel;
    QLabel *videoDisplayLabel;
    QWidget *playerControlsContainer, *timecodeJumpWidget, *controlButtonsWidget;
    QLineEdit *timecodeEdit;
    QPushButton *jumpButton, *prevFrameButton, *playFrameByFrameButton, *playSmoothButton, *nextFrameButton;
    QSlider *timelineSlider;
    QLabel *currentTimeLabel, *totalTimeLabel;
    QWidget *thumbnailStripWidget;
    QSplitter *mainSplitter;

    // Backend
    QThread *analysisThread;
    VideoProcessor *videoProcessor;

    // Settings
    double m_sceneThreshold;
    int m_rewindFrames;
    int m_playByFrameFps;
    bool m_useHwAccel;
    QString m_hwAccelType;
    double m_blackFrameThreshold;
    double m_blackBorderPixelThreshold;

    // State
    QString currentVideoPath;
    QList<AnalysisResult> currentResults;
    bool m_analysisError = false;
    bool m_isAnalysisInProgress = false;
};

#endif // VIDEOWIDGET_H
