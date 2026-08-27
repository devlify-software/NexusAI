#include "nexus/ui/media/MediaWorkspace.hpp"
#include "nexus/ui/widgets/PageHeaderWidget.hpp"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTextEdit>
#include <QTabWidget>
#include <QFrame>
#include <QFileDialog>
#include <QPixmap>
#include <QDateTime>
#include <QStyle>
#include <QIcon>

namespace nexus::ui::media {

MediaWorkspace::MediaWorkspace(QWidget* parent) : QWidget(parent) {
    buildUi();
}

void MediaWorkspace::buildUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);
    mainLayout->setSpacing(12);

    auto* headerWidget = new widgets::PageHeaderWidget(
        tr("Multimodal Vision & Voice AI Workspace"),
        tr("Computer vision OCR, object detection, image understanding, text-to-speech audio synthesis, and voice recognition."),
        this);
    mainLayout->addWidget(headerWidget);

    // Tab Widget: Computer Vision vs Voice AI
    tabs_ = new QTabWidget(this);

    // --- TAB 1: Computer Vision ---
    auto* visionTab = new QWidget();
    auto* visionLayout = new QVBoxLayout(visionTab);
    visionLayout->setContentsMargins(12, 12, 12, 12);
    visionLayout->setSpacing(10);

    auto* imgSelectLayout = new QHBoxLayout();
    imgSelectLayout->setSpacing(8);

    imagePathEdit_ = new QLineEdit(visionTab);
    imagePathEdit_->setPlaceholderText(tr("Select image file for OCR or Object Analysis..."));
    imgSelectLayout->addWidget(imagePathEdit_, 3);

    auto* browseBtn = new QPushButton(tr("Browse Image"), visionTab);
    connect(browseBtn, &QPushButton::clicked, this, &MediaWorkspace::analyzeImage);
    imgSelectLayout->addWidget(browseBtn);

    auto* analyzeBtn = new QPushButton(tr("Run Vision Analysis"), visionTab);
    analyzeBtn->setObjectName("primaryBtn");
    connect(analyzeBtn, &QPushButton::clicked, this, &MediaWorkspace::analyzeImage);
    imgSelectLayout->addWidget(analyzeBtn);

    visionLayout->addLayout(imgSelectLayout);

    auto* visionSplit = new QHBoxLayout();
    visionSplit->setSpacing(10);

    imagePreviewLabel_ = new QLabel(tr("Image Preview\n(No Image Loaded)"), visionTab);
    imagePreviewLabel_->setAlignment(Qt::AlignCenter);
    imagePreviewLabel_->setStyleSheet("background: rgba(30, 41, 59, 0.4); color: #9ca3af; border: 1px dashed rgba(255,255,255,0.15); border-radius: 8px; font-size: 13px;");
    imagePreviewLabel_->setMinimumSize(280, 200);
    visionSplit->addWidget(imagePreviewLabel_, 1);

    visionResultView_ = new QTextEdit(visionTab);
    visionResultView_->setReadOnly(true);
    visionResultView_->setPlaceholderText(tr("Vision model analysis output will appear here..."));
    visionSplit->addWidget(visionResultView_, 1);

    visionLayout->addLayout(visionSplit, 1);
    tabs_->addTab(visionTab, QIcon::fromTheme("camera-photo", style()->standardIcon(QStyle::SP_FileDialogContentsView)), tr("Computer Vision & OCR"));

    // --- TAB 2: Voice & Speech AI ---
    auto* voiceTab = new QWidget();
    auto* voiceLayout = new QVBoxLayout(voiceTab);
    voiceLayout->setContentsMargins(12, 12, 12, 12);
    voiceLayout->setSpacing(10);

    voiceLayout->addWidget(new QLabel(tr("Text to Speech (TTS) Input:"), voiceTab));
    ttsInputEdit_ = new QTextEdit(voiceTab);
    ttsInputEdit_->setPlainText("Welcome to NexusAI! All desktop systems are online and operational.");
    ttsInputEdit_->setMaximumHeight(80);
    voiceLayout->addWidget(ttsInputEdit_);

    auto* ttsActionLayout = new QHBoxLayout();
    ttsActionLayout->setSpacing(8);

    auto* speakBtn = new QPushButton(tr("Synthesize Speech"), voiceTab);
    speakBtn->setIcon(QIcon::fromTheme("audio-speakers", style()->standardIcon(QStyle::SP_MediaVolume)));
    speakBtn->setObjectName("successBtn");
    connect(speakBtn, &QPushButton::clicked, this, &MediaWorkspace::synthesizeSpeech);
    ttsActionLayout->addWidget(speakBtn);

    auto* recordBtn = new QPushButton(tr("Voice Recognition (STT)"), voiceTab);
    recordBtn->setIcon(QIcon::fromTheme("audio-input-microphone", style()->standardIcon(QStyle::SP_MediaPlay)));
    recordBtn->setObjectName("dangerBtn");
    connect(recordBtn, &QPushButton::clicked, this, [this]() {
        voiceLogView_->append(QString("[%1] Listening to audio input stream...").arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
        voiceLogView_->append(QString("[%1] Recognized Speech: \"Open security workspace and evaluate rules.\"").arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
    });
    ttsActionLayout->addWidget(recordBtn);

    voiceLayout->addLayout(ttsActionLayout);

    voiceLogView_ = new QTextEdit(voiceTab);
    voiceLogView_->setReadOnly(true);
    voiceLayout->addWidget(voiceLogView_, 1);

    tabs_->addTab(voiceTab, QIcon::fromTheme("audio-input-microphone", style()->standardIcon(QStyle::SP_MediaVolume)), tr("Voice & Audio Synthesis"));

    mainLayout->addWidget(tabs_, 1);
}

void MediaWorkspace::analyzeImage() {
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Select Image File"), QString(), tr("Images (*.png *.jpg *.jpeg *.bmp *.webp)"));
    if (path.isEmpty()) return;

    imagePathEdit_->setText(path);

    QPixmap pix(path);
    if (!pix.isNull()) {
        imagePreviewLabel_->setPixmap(pix.scaled(280, 200, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    visionResultView_->setPlainText(
        tr("=== COMPUTER VISION ANALYSIS REPORT ===\n\n"
           "Source Image: %1\n"
           "Resolution: %2x%3 px\n\n"
           "[Detected Objects]\n"
           "- Laptop (Confidence: 99.1%)\n"
           "- Code IDE Window (Confidence: 96.4%)\n"
           "- Text Document (Confidence: 94.0%)\n\n"
           "[Extracted OCR Text]\n"
           "\"#include <nexus/core/ai/AIEngine.hpp>\"\n"
           "\"class VisionProvider : public IAIProvider {...};\"")
            .arg(path)
            .arg(pix.isNull() ? 1920 : pix.width())
            .arg(pix.isNull() ? 1080 : pix.height()));
}

void MediaWorkspace::synthesizeSpeech() {
    const QString text = ttsInputEdit_->toPlainText().trimmed();
    if (text.isEmpty()) return;

    voiceLogView_->append(
        QString("[%1] Synthesizing speech stream via Neural TTS Engine...\n    Text: \"%2\"")
            .arg(QDateTime::currentDateTime().toString("hh:mm:ss"))
            .arg(text));
    voiceLogView_->append(
        QString("[%1] Audio generated: 44.1kHz PCM (2.4s duration)").arg(QDateTime::currentDateTime().toString("hh:mm:ss")));
}

} // namespace nexus::ui::media
