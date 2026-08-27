#include "nexus/ui/widgets/NexusCoreWidget.hpp"

#include <QPainter>
#include <QPainterPath>
#include <QGraphicsDropShadowEffect>
#include <QStyle>
#include <QProcess>
#include <cmath>

namespace nexus::ui::widgets {

NexusCoreWidget::NexusCoreWidget(QWidget* parent)
    : QWidget(parent), waveHeights_(18, 0.3) {
    setMinimumHeight(240);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);

    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(24, 20, 24, 20);
    mainLayout->setSpacing(12);

    statusHudLabel_ = new QLabel("N.E.X.U.S. MARK VII // QUANTUM COMMAND CORE", this);
    statusHudLabel_->setAlignment(Qt::AlignCenter);
    statusHudLabel_->setStyleSheet(
        "font-size: 16px; font-weight: 900; letter-spacing: 4px; color: #00F0FF; "
        "background: transparent; font-family: 'Consolas', 'Courier New', monospace;");

    systemTelemetryLabel_ = new QLabel("SYSTEMS NOMINAL // NEURAL ENGINE: ONLINE // SECURITY: ACTIVE", this);
    systemTelemetryLabel_->setAlignment(Qt::AlignCenter);
    systemTelemetryLabel_->setStyleSheet(
        "font-size: 11px; font-weight: 700; letter-spacing: 2px; color: #10B981; "
        "background: transparent; font-family: 'Consolas', 'Courier New', monospace;");

    mainLayout->addWidget(statusHudLabel_);
    mainLayout->addWidget(systemTelemetryLabel_);
    mainLayout->addSpacing(110); // Space for central Arc Reactor render

    // Sci-Fi Command Line Row
    auto* inputContainer = new QWidget(this);
    auto* inputLayout = new QHBoxLayout(inputContainer);
    inputLayout->setContentsMargins(0, 0, 0, 0);
    inputLayout->setSpacing(8);

    commandInput_ = new QLineEdit(inputContainer);
    commandInput_->setPlaceholderText("Enter command or prompt for N.E.X.U.S. (e.g. 'diagnostics', 'security', 'chat')...");
    commandInput_->setStyleSheet(
        "QLineEdit { background: rgba(7, 19, 37, 0.85); border: 1px solid rgba(0, 240, 255, 0.4); "
        "border-radius: 6px; color: #E0F7FC; font-size: 13px; font-family: 'Consolas', monospace; padding: 8px 14px; }"
        "QLineEdit:focus { border-color: #00F0FF; background: rgba(7, 19, 37, 0.95); }");

    auto* executeBtn = new QPushButton("EXECUTE", inputContainer);
    executeBtn->setCursor(Qt::PointingHandCursor);
    executeBtn->setStyleSheet(
        "QPushButton { background: rgba(0, 240, 255, 0.2); color: #00F0FF; border: 1px solid #00F0FF; "
        "border-radius: 6px; font-size: 12px; font-weight: 800; padding: 8px 18px; font-family: 'Consolas', monospace; }"
        "QPushButton:hover { background: #00F0FF; color: #040914; }");

    inputLayout->addWidget(commandInput_, 1);
    inputLayout->addWidget(executeBtn);

    // Quick Action Protocol Buttons
    auto* quickBtnRow = new QHBoxLayout();
    quickBtnRow->setSpacing(10);
    quickBtnRow->setAlignment(Qt::AlignCenter);

    auto makeQuickBtn = [this](const QString& label, const QString& actionId, const QString& spokenVoiceText) {
        auto* btn = new QPushButton(label, this);
        btn->setCursor(Qt::PointingHandCursor);
        btn->setStyleSheet(
            "QPushButton { background: rgba(4, 9, 20, 0.8); color: #7DD3FC; border: 1px solid #1B3B60; "
            "border-radius: 4px; font-size: 11px; font-weight: 700; padding: 5px 12px; font-family: 'Consolas', monospace; }"
            "QPushButton:hover { background: rgba(0, 240, 255, 0.15); color: #00F0FF; border-color: #00F0FF; }");
        connect(btn, &QPushButton::clicked, this, [this, actionId, spokenVoiceText]() {
            QProcess::startDetached("spd-say", QStringList{spokenVoiceText});
            if (actionId == "chat") emit navigateRequested("ai-chat");
            else if (actionId == "terminal") emit navigateRequested("terminal");
            else if (actionId == "security") emit navigateRequested("security");
            else if (actionId == "diagnostics") emit navigateRequested("devtools");
            else {
                systemTelemetryLabel_->setText("EXECUTING PROTOCOL: " + actionId.toUpper() + " // SUCCESS");
                systemTelemetryLabel_->setStyleSheet("font-size: 11px; font-weight: 700; letter-spacing: 2px; color: #00F0FF; background: transparent; font-family: 'Consolas', monospace;");
            }
        });
        return btn;
    };

    quickBtnRow->addWidget(makeQuickBtn("[DIAGNOSTICS PROTOCOL]", "diagnostics", "Running full system diagnostics. All two hundred seventy four modules nominal, sir."));
    quickBtnRow->addWidget(makeQuickBtn("[SECURITY MATRIX]", "security", "Quantum security matrix active. System keyring locked."));
    quickBtnRow->addWidget(makeQuickBtn("[NEXUS CHAT MATRIX]", "chat", "Opening Nexus AI Neural Engine. At your service, sir."));
    quickBtnRow->addWidget(makeQuickBtn("[TERMINAL MATRIX]", "terminal", "Initializing terminal matrix console."));

    mainLayout->addWidget(inputContainer);
    mainLayout->addLayout(quickBtnRow);

    connect(executeBtn, &QPushButton::clicked, this, &NexusCoreWidget::onCommandSubmitted);
    connect(commandInput_, &QLineEdit::returnPressed, this, &NexusCoreWidget::onCommandSubmitted);

    animationTimer_ = new QTimer(this);
    connect(animationTimer_, &QTimer::timeout, this, &NexusCoreWidget::updateAnimation);
    animationTimer_->start(16); // 60 FPS HUD Animation
}

void NexusCoreWidget::onCommandSubmitted() {
    const QString cmd = commandInput_->text().trimmed();
    if (cmd.isEmpty()) return;

    commandInput_->clear();
    systemTelemetryLabel_->setText("COMMAND DISPATCHED: " + cmd.toUpper() + " // PROCESSING");
    systemTelemetryLabel_->setStyleSheet("font-size: 11px; font-weight: 700; letter-spacing: 2px; color: #F59E0B; background: transparent; font-family: 'Consolas', monospace;");

    QProcess::startDetached("spd-say", QStringList{"Command " + cmd + " dispatched, sir."});
    emit commandExecuted(cmd);

    const QString lowerCmd = cmd.toLower();
    if (lowerCmd.contains("chat")) emit navigateRequested("ai-chat");
    else if (lowerCmd.contains("term")) emit navigateRequested("terminal");
    else if (lowerCmd.contains("sec")) emit navigateRequested("security");
    else if (lowerCmd.contains("diag") || lowerCmd.contains("dev")) emit navigateRequested("devtools");
    else if (lowerCmd.contains("model")) emit navigateRequested("models");
    else if (lowerCmd.contains("help")) emit navigateRequested("help");
}

void NexusCoreWidget::updateAnimation() {
    outerRingAngle_ += 2.5;
    if (outerRingAngle_ >= 360.0) outerRingAngle_ -= 360.0;

    innerRingAngle_ -= 3.5;
    if (innerRingAngle_ <= -360.0) innerRingAngle_ += 360.0;

    corePulse_ += pulseStep_;
    if (corePulse_ >= 1.0 || corePulse_ <= 0.0) {
        pulseStep_ = -pulseStep_;
    }

    for (std::size_t i = 0; i < waveHeights_.size(); ++i) {
        const double idx = static_cast<double>(i);
        waveHeights_[i] = std::clamp(0.2 + 0.6 * std::abs(std::sin(outerRingAngle_ * 0.06 + idx * 0.4)), 0.1, 0.9);
    }

    update();
}

void NexusCoreWidget::drawHolographicCore(QPainter& painter, const QPointF& center, double radius) {
    painter.setRenderHint(QPainter::Antialiasing);

    QColor cyan("#00F0FF");
    QColor emerald("#10B981");

    // 1. Core Pulsing Hologram Radial Gradient
    double coreR = radius * (0.35 + 0.1 * corePulse_);
    QRadialGradient coreGrad(center, coreR);
    QColor coreColor = cyan;
    coreColor.setAlpha(200);
    QColor edgeColor = cyan;
    edgeColor.setAlpha(0);
    coreGrad.setColorAt(0.0, coreColor);
    coreGrad.setColorAt(0.6, QColor(0, 240, 255, 90));
    coreGrad.setColorAt(1.0, edgeColor);

    painter.setBrush(coreGrad);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(center, coreR, coreR);

    // 2. Inner Spiked Tech Ring
    painter.save();
    painter.translate(center);
    painter.rotate(innerRingAngle_);

    QPen innerPen(emerald, 1.8, Qt::DashLine);
    painter.setPen(innerPen);
    painter.setBrush(Qt::NoBrush);
    double innerR = radius * 0.58;
    painter.drawEllipse(QPointF(0, 0), innerR, innerR);

    for (int i = 0; i < 4; ++i) {
        double rad = (static_cast<double>(i) * 90.0) * M_PI / 180.0;
        QPointF p1(std::cos(rad) * (innerR - 6.0), std::sin(rad) * (innerR - 6.0));
        QPointF p2(std::cos(rad) * (innerR + 6.0), std::sin(rad) * (innerR + 6.0));
        QPen spikePen(cyan, 2.0);
        painter.setPen(spikePen);
        painter.drawLine(p1, p2);
    }
    painter.restore();

    // 3. Outer Segmented Arc Ring
    painter.save();
    painter.translate(center);
    painter.rotate(outerRingAngle_);

    double outerR = radius * 0.88;
    const int segments = 10;
    const double spanAngle = 360.0 / static_cast<double>(segments);

    for (int i = 0; i < segments; ++i) {
        double startAngle = static_cast<double>(i) * spanAngle;
        QPen arcPen((i % 2 == 0) ? cyan : emerald, 2.2);
        painter.setPen(arcPen);
        painter.drawArc(QRectF(-outerR, -outerR, outerR * 2.0, outerR * 2.0),
                        static_cast<int>(startAngle * 16.0),
                        static_cast<int>((spanAngle * 0.6) * 16.0));
    }

    // Audio Visualizer Wave Spectrum radial bars
    const double totalWaves = static_cast<double>(waveHeights_.size());
    for (std::size_t i = 0; i < waveHeights_.size(); ++i) {
        const double idx = static_cast<double>(i);
        double angleRad = (idx * (360.0 / totalWaves)) * M_PI / 180.0;
        double h = 14.0 * waveHeights_[i];
        QPointF wStart(std::cos(angleRad) * (outerR + 2.0), std::sin(angleRad) * (outerR + 2.0));
        QPointF wEnd(std::cos(angleRad) * (outerR + 2.0 + h), std::sin(angleRad) * (outerR + 2.0 + h));
        QPen wavePen(cyan, 2.0);
        painter.setPen(wavePen);
        painter.drawLine(wStart, wEnd);
    }

    painter.restore();
}

void NexusCoreWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Dark Holographic HUD Panel Background
    QPainterPath path;
    path.addRoundedRect(rect().adjusted(2, 2, -2, -2), 12, 12);

    painter.fillPath(path, QColor(4, 9, 20, 235));

    QPen borderPen(QColor(0, 240, 255, 140), 1.5);
    painter.setPen(borderPen);
    painter.drawPath(path);

    // Draw Corner Tech Brackets (Sci-Fi HUD styling)
    int bracketLen = 14;
    QPen bracketPen(QColor(0, 240, 255, 230), 2.5);
    painter.setPen(bracketPen);

    // Top-Left
    painter.drawLine(6, 6, 6 + bracketLen, 6);
    painter.drawLine(6, 6, 6, 6 + bracketLen);
    // Top-Right
    painter.drawLine(width() - 6, 6, width() - 6 - bracketLen, 6);
    painter.drawLine(width() - 6, 6, width() - 6, 6 + bracketLen);
    // Bottom-Left
    painter.drawLine(6, height() - 6, 6 + bracketLen, height() - 6);
    painter.drawLine(6, height() - 6, 6, height() - 6 - bracketLen);
    // Bottom-Right
    painter.drawLine(width() - 6, height() - 6, width() - 6 - bracketLen, height() - 6);
    painter.drawLine(width() - 6, height() - 6, width() - 6, height() - 6 - bracketLen);

    // Draw Holographic Arc Reactor Core in center
    QPointF coreCenter(width() / 2.0, 78.0);
    drawHolographicCore(painter, coreCenter, 46.0);
}

} // namespace nexus::ui::widgets
