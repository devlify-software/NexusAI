#pragma once

#include <QWidget>
#include <QPoint>
#include <QTimer>
#include <memory>
#include <vector>

class QGraphicsDropShadowEffect;
class QLabel;

namespace nexus::core::ai {
class AIEngine;
}
namespace nexus::core::voice {
class VoiceEngine;
enum class VoiceState;
}

namespace nexus::ui::widgets {

/// A frameless, draggable, JARVIS-inspired holographic Arc-Reactor desktop widget
/// displaying animated listening/thinking/speaking visual waveforms and mic indicators.
class FloatingVoiceWidget final : public QWidget {
    Q_OBJECT

public:
    enum class State {
        Standby,
        Listening,
        Thinking,
        Speaking
    };

    explicit FloatingVoiceWidget(std::shared_ptr<core::ai::AIEngine> aiEngine = nullptr,
                                 std::shared_ptr<core::voice::VoiceEngine> voiceEngine = nullptr,
                                 QWidget* parent = nullptr);
    ~FloatingVoiceWidget() override = default;

    void setListening(bool listening);
    void setState(State state);
    [[nodiscard]] bool isListening() const { return state_ == State::Listening; }

    void setVoiceEngine(std::shared_ptr<core::voice::VoiceEngine> voiceEngine);

signals:
    void voiceToggleRequested(bool active);
    void openMainWindowRequested();

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;

private:
    void updateAnimation();
    void drawArcReactor(QPainter& painter, const QPointF& center, double radius);
    void syncFromVoiceState(core::voice::VoiceState voiceState);

    std::shared_ptr<core::ai::AIEngine> aiEngine_;
    std::shared_ptr<core::voice::VoiceEngine> voiceEngine_;

    State state_ = State::Standby;
    QPoint dragPosition_;

    // Animation state variables
    double outerRingAngle_ = 0.0;
    double innerRingAngle_ = 0.0;
    double corePulse_ = 0.0;
    double pulseStep_ = 0.05;
    double currentMicLevel_ = 0.0;
    std::vector<double> waveHeights_;

    QGraphicsDropShadowEffect* shadowEffect_ = nullptr;
    QLabel* titleLabel_ = nullptr;
    QLabel* statusLabel_ = nullptr;
    QTimer* animationTimer_ = nullptr;
};

} // namespace nexus::ui::widgets
