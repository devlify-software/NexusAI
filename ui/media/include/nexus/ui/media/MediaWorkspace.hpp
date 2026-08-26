#pragma once

#include <QWidget>
#include <memory>

QT_BEGIN_NAMESPACE
class QLineEdit;
class QLabel;
class QPushButton;
class QTextEdit;
class QTabWidget;
QT_END_NAMESPACE

namespace nexus::ui::media {

/// MediaWorkspace provides Vision (Image Analysis / OCR / Object Detection) and Voice (TTS / Speech-to-Text) capabilities.
class MediaWorkspace : public QWidget {
    Q_OBJECT

public:
    explicit MediaWorkspace(QWidget* parent = nullptr);
    ~MediaWorkspace() override = default;

private:
    void buildUi();
    void analyzeImage();
    void synthesizeSpeech();

    QTabWidget* tabs_ = nullptr;

    // Vision tab controls
    QLineEdit* imagePathEdit_ = nullptr;
    QLabel* imagePreviewLabel_ = nullptr;
    QTextEdit* visionResultView_ = nullptr;

    // Voice tab controls
    QTextEdit* ttsInputEdit_ = nullptr;
    QTextEdit* voiceLogView_ = nullptr;
    QLabel* voiceStatusLabel_ = nullptr;
};

} // namespace nexus::ui::media
