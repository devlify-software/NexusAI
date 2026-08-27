#include "nexus/ui/widgets/FloatingVoiceWidget.hpp"
#include "nexus/core/ai/AIEngine.hpp"
#include "nexus/core/voice/VoiceEngine.hpp"

#include <QGraphicsDropShadowEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <QProcess>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>
#include <cmath>

namespace nexus::ui::widgets {

FloatingVoiceWidget::FloatingVoiceWidget(std::shared_ptr<core::ai::AIEngine> aiEngine,
                                         std::shared_ptr<core::voice::VoiceEngine> voiceEngine,
                                         QWidget* parent)
    : QWidget(parent, Qt::WindowStaysOnTopHint | Qt::FramelessWindowHint | Qt::Tool),
      aiEngine_(std::move(aiEngine)),
      voiceEngine_(std::move(voiceEngine)),
      waveHeights_(12, 0.2) {
    setAttribute(Qt::WA_TranslucentBackground);
    setFixedSize(260, 90);

    shadowEffect_ = new QGraphicsDropShadowEffect(this);
    shadowEffect_->setBlurRadius(25);
    shadowEffect_->setColor(QColor(0, 240, 255, 140));
    shadowEffect_->setOffset(0, 0);
    setGraphicsEffect(shadowEffect_);

    auto* layout = new QHBoxLayout(this);
    layout->setContentsMargins(95, 10, 10, 10);
    layout->setSpacing(6);

    auto* textContainer = new QWidget(this);
    auto* textLayout = new QVBoxLayout(textContainer);
    textLayout->setContentsMargins(0, 2, 0, 2);
    textLayout->setSpacing(2);

    titleLabel_ = new QLabel("N.E.X.U.S.", textContainer);
    titleLabel_->setStyleSheet("font-size: 14px; font-weight: 900; letter-spacing: 3px; color: #00F0FF; background: transparent; font-family: 'Consolas', 'Courier New', monospace;");

    statusLabel_ = new QLabel("JARVIS // READY", textContainer);
    statusLabel_->setStyleSheet("font-size: 9px; font-weight: 700; color: #7DD3FC; background: transparent; font-family: 'Consolas', 'Courier New', monospace;");

    textLayout->addWidget(titleLabel_);
    textLayout->addWidget(statusLabel_);

    auto* expandBtn = new QPushButton("↗", this);
    expandBtn->setFixedSize(24, 24);
    expandBtn->setCursor(Qt::PointingHandCursor);
    expandBtn->setToolTip(tr("Expand NexusAI Main Workspace"));
    expandBtn->setStyleSheet(
        "QPushButton { background: rgba(0, 240, 255, 0.15); color: #00F0FF; border-radius: 12px; border: 1px solid rgba(0, 240, 255, 0.4); font-size: 12px; font-weight: bold; }"
        "QPushButton:hover { background: rgba(0, 240, 255, 0.4); color: #FFFFFF; border-color: #00F0FF; }");

    layout->addWidget(textContainer, 1);
    layout->addWidget(expandBtn);

    connect(expandBtn, &QPushButton::clicked, this, &FloatingVoiceWidget::openMainWindowRequested);

    if (voiceEngine_) {
        setVoiceEngine(voiceEngine_);
    }

    // High-FPS holographic reactor animation loop (60 FPS)
    animationTimer_ = new QTimer(this);
    connect(animationTimer_, &QTimer::timeout, this, &FloatingVoiceWidget::updateAnimation);
    animationTimer_->start(16);
}

void FloatingVoiceWidget::setVoiceEngine(std::shared_ptr<core::voice::VoiceEngine> voiceEngine) {
    voiceEngine_ = std::move(voiceEngine);
    if (!voiceEngine_) return;

    connect(voiceEngine_.get(), &core::voice::VoiceEngine::stateChanged,
            this, &FloatingVoiceWidget::syncFromVoiceState);

    connect(voiceEngine_.get(), &core::voice::VoiceEngine::micLevelChanged, this, [this](double level) {
        currentMicLevel_ = level;
    });

    connect(voiceEngine_.get(), &core::voice::VoiceEngine::partialTranscript, this, [this](const QString& text) {
        statusLabel_->setText(text.left(25));
    });

    syncFromVoiceState(voiceEngine_->state());
}

void FloatingVoiceWidget::syncFromVoiceState(core::voice::VoiceState voiceState) {
    switch (voiceState) {
        case core::voice::VoiceState::Listening:
            setState(State::Listening);
            break;
        case core::voice::VoiceState::Thinking:
            setState(State::Thinking);
            break;
        case core::voice::VoiceState::Speaking:
            setState(State::Speaking);
            break;
        case core::voice::VoiceState::Idle:
        default:
            setState(State::Standby);
            break;
    }
}

void FloatingVoiceWidget::setListening(bool listening) {
    if (voiceEngine_) {
        if (listening) voiceEngine_->startListening();
        else voiceEngine_->stopListening();
    } else {
        setState(listening ? State::Listening : State::Standby);
    }
}

void FloatingVoiceWidget::setState(State state) {
    state_ = state;
    if (state_ == State::Listening) {
        statusLabel_->setText("LISTENING // STT ACTIVE");
        statusLabel_->setStyleSheet("font-size: 9px; font-weight: 700; color: #10B981; background: transparent; font-family: 'Consolas', 'Courier New', monospace;");
        titleLabel_->setStyleSheet("font-size: 14px; font-weight: 900; letter-spacing: 3px; color: #10B981; background: transparent; font-family: 'Consolas', 'Courier New', monospace;");
        shadowEffect_->setColor(QColor(16, 185, 129, 180));
    } else if (state_ == State::Thinking) {
        statusLabel_->setText("THINKING // REASONING CHUNK");
        statusLabel_->setStyleSheet("font-size: 9px; font-weight: 700; color: #F59E0B; background: transparent; font-family: 'Consolas', 'Courier New', monospace;");
        titleLabel_->setStyleSheet("font-size: 14px; font-weight: 900; letter-spacing: 3px; color: #F59E0B; background: transparent; font-family: 'Consolas', 'Courier New', monospace;");
        shadowEffect_->setColor(QColor(245, 158, 11, 180));
    } else if (state_ == State::Speaking) {
        statusLabel_->setText("SPEAKING // PIPER TTS");
        statusLabel_->setStyleSheet("font-size: 9px; font-weight: 700; color: #A855F7; background: transparent; font-family: 'Consolas', 'Courier New', monospace;");
        titleLabel_->setStyleSheet("font-size: 14px; font-weight: 900; letter-spacing: 3px; color: #A855F7; background: transparent; font-family: 'Consolas', 'Courier New', monospace;");
        shadowEffect_->setColor(QColor(168, 85, 247, 180));
    } else {
        statusLabel_->setText("JARVIS // READY");
        statusLabel_->setStyleSheet("font-size: 9px; font-weight: 700; color: #7DD3FC; background: transparent; font-family: 'Consolas', 'Courier New', monospace;");
        titleLabel_->setStyleSheet("font-size: 14px; font-weight: 900; letter-spacing: 3px; color: #00F0FF; background: transparent; font-family: 'Consolas', 'Courier New', monospace;");
        shadowEffect_->setColor(QColor(0, 240, 255, 140));
    }
    update();
}

void FloatingVoiceWidget::updateAnimation() {
    // Rotate rings
    outerRingAngle_ += (state_ == State::Listening ? 4.0 : state_ == State::Speaking ? 5.0 : 1.5);
    if (outerRingAngle_ >= 360.0) outerRingAngle_ -= 360.0;

    innerRingAngle_ -= (state_ == State::Listening ? 6.0 : state_ == State::Speaking ? 7.0 : 2.0);
    if (innerRingAngle_ <= -360.0) innerRingAngle_ += 360.0;

    // Pulse core glow
    corePulse_ += pulseStep_;
    if (corePulse_ >= 1.0 || corePulse_ <= 0.0) {
        pulseStep_ = -pulseStep_;
    }

    // Dynamic wave simulation when listening or speaking
    if (state_ == State::Listening || state_ == State::Speaking) {
        for (std::size_t i = 0; i < waveHeights_.size(); ++i) {
            const double idx = static_cast<double>(i);
            double baseWave = currentMicLevel_ * 3.0 + 0.2;
            waveHeights_[i] = std::clamp(baseWave * std::abs(std::sin(outerRingAngle_ * 0.05 + idx * 0.5)), 0.1, 1.0);
        }
    }

    update();
}

void FloatingVoiceWidget::drawArcReactor(QPainter& painter, const QPointF& center, double radius) {
    painter.setRenderHint(QPainter::Antialiasing);

    QColor themeColor = (state_ == State::Listening) ? QColor(16, 185, 129) :
                        (state_ == State::Thinking)  ? QColor(245, 158, 11) :
                        (state_ == State::Speaking)  ? QColor(168, 85, 247) :
                                                       QColor(0, 240, 255);

    // 1. Glowing Core Radial Gradient
    double coreRadius = radius * (0.35 + 0.1 * corePulse_);
    QRadialGradient coreGrad(center, coreRadius);
    QColor coreColor = themeColor;
    coreColor.setAlpha(220);
    QColor edgeColor = themeColor;
    edgeColor.setAlpha(0);
    coreGrad.setColorAt(0.0, coreColor);
    coreGrad.setColorAt(0.6, QColor(themeColor.red(), themeColor.green(), themeColor.blue(), 100));
    coreGrad.setColorAt(1.0, edgeColor);

    painter.setBrush(coreGrad);
    painter.setPen(Qt::NoPen);
    painter.drawEllipse(center, coreRadius, coreRadius);

    // 2. Inner Tech Ring (Counter-clockwise rotation)
    painter.save();
    painter.translate(center);
    painter.rotate(innerRingAngle_);

    QPen innerPen(themeColor, 1.8, Qt::DashLine);
    painter.setPen(innerPen);
    painter.setBrush(Qt::NoBrush);
    double innerR = radius * 0.55;
    painter.drawEllipse(QPointF(0, 0), innerR, innerR);

    // Tri-node core spikes
    for (int i = 0; i < 3; ++i) {
        double rad = (static_cast<double>(i) * 120.0) * M_PI / 180.0;
        QPointF p1(std::cos(rad) * (innerR - 4.0), std::sin(rad) * (innerR - 4.0));
        QPointF p2(std::cos(rad) * (innerR + 6.0), std::sin(rad) * (innerR + 6.0));
        QPen spikePen(themeColor, 2.5);
        painter.setPen(spikePen);
        painter.drawLine(p1, p2);
    }
    painter.restore();

    // 3. Outer Segmented Arc Ring (Clockwise rotation)
    painter.save();
    painter.translate(center);
    painter.rotate(outerRingAngle_);

    double outerR = radius * 0.85;
    const int segments = 8;
    const double spanAngle = 360.0 / static_cast<double>(segments);

    for (int i = 0; i < segments; ++i) {
        double startAngle = static_cast<double>(i) * spanAngle;
        QPen arcPen(themeColor, (i % 2 == 0) ? 3.0 : 1.5);
        painter.setPen(arcPen);
        painter.drawArc(QRectF(-outerR, -outerR, outerR * 2.0, outerR * 2.0),
                        static_cast<int>(startAngle * 16.0),
                        static_cast<int>((spanAngle * 0.65) * 16.0));
    }

    // Audio Visualizer Waveforms protruding radially
    if (state_ == State::Listening || state_ == State::Speaking) {
        const double totalWaves = static_cast<double>(waveHeights_.size());
        for (std::size_t i = 0; i < waveHeights_.size(); ++i) {
            const double idx = static_cast<double>(i);
            double angleRad = (idx * (360.0 / totalWaves)) * M_PI / 180.0;
            double h = 8.0 * waveHeights_[i];
            QPointF wStart(std::cos(angleRad) * (outerR + 2.0), std::sin(angleRad) * (outerR + 2.0));
            QPointF wEnd(std::cos(angleRad) * (outerR + 2.0 + h), std::sin(angleRad) * (outerR + 2.0 + h));
            QPen wavePen(themeColor, 2.0);
            painter.setPen(wavePen);
            painter.drawLine(wStart, wEnd);
        }
    }

    painter.restore();
}

void FloatingVoiceWidget::mousePressEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        dragPosition_ = event->globalPosition().toPoint() - frameGeometry().topLeft();
        if (voiceEngine_) {
            bool nextListening = (state_ != State::Listening);
            setListening(nextListening);
            emit voiceToggleRequested(nextListening);
            QProcess::startDetached("spd-say", QStringList{nextListening ? "Listening for your command, sir." : "Nexus voice standby."});
        } else {
            if (state_ == State::Standby) {
                setState(State::Listening);
                QProcess::startDetached("spd-say", QStringList{"Listening for your voice command, sir."});
            } else if (state_ == State::Listening) {
                setState(State::Thinking);
                QProcess::startDetached("spd-say", QStringList{"Processing neural reasoning, sir."});
            } else if (state_ == State::Thinking) {
                setState(State::Speaking);
                QProcess::startDetached("spd-say", QStringList{"Nexus speech synthesis active, sir."});
            } else {
                setState(State::Standby);
                QProcess::startDetached("spd-say", QStringList{"Nexus in standby mode, sir."});
            }
        }
        event->accept();
    }
}

void FloatingVoiceWidget::mouseDoubleClickEvent(QMouseEvent* event) {
    if (event->button() == Qt::LeftButton) {
        if (voiceEngine_) {
            voiceEngine_->stopSpeaking(); // Barge-in interrupt
        }
        event->accept();
    }
}

void FloatingVoiceWidget::mouseMoveEvent(QMouseEvent* event) {
    if (event->buttons() & Qt::LeftButton) {
        move(event->globalPosition().toPoint() - dragPosition_);
        event->accept();
    }
}

void FloatingVoiceWidget::paintEvent(QPaintEvent* /*event*/) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);

    // Holographic Translucent Background HUD Capsule
    QPainterPath path;
    path.addRoundedRect(rect().adjusted(2, 2, -2, -2), 20, 20);

    QColor bgColor = (state_ == State::Listening) ? QColor(8, 20, 18, 230) :
                     (state_ == State::Thinking)  ? QColor(24, 18, 10, 230) :
                     (state_ == State::Speaking)  ? QColor(20, 10, 24, 230) :
                                                    QColor(6, 16, 26, 230);

    QColor borderColor = (state_ == State::Listening) ? QColor(16, 185, 129, 180) :
                          (state_ == State::Thinking)  ? QColor(245, 158, 11, 180) :
                          (state_ == State::Speaking)  ? QColor(168, 85, 247, 180) :
                                                         QColor(0, 240, 255, 160);

    painter.fillPath(path, bgColor);

    QPen borderPen(borderColor, 1.5);
    painter.setPen(borderPen);
    painter.drawPath(path);

    // Draw Holographic Arc Reactor on left side (Center x=45, y=height/2)
    QPointF reactorCenter(45.0, height() / 2.0);
    drawArcReactor(painter, reactorCenter, 32.0);
}

} // namespace nexus::ui::widgets
