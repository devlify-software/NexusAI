#pragma once

#include <QWidget>
#include <QTimer>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <memory>
#include <vector>

namespace nexus::ui::widgets {

/// A full-scale JARVIS-inspired NEXUS Holographic Central Command Reactor widget
class NexusCoreWidget final : public QWidget {
    Q_OBJECT

public:
    explicit NexusCoreWidget(QWidget* parent = nullptr);
    ~NexusCoreWidget() override = default;

signals:
    void commandExecuted(const QString& command);
    void navigateRequested(const QString& workspaceId);

private slots:
    void updateAnimation();
    void onCommandSubmitted();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    void drawHolographicCore(QPainter& painter, const QPointF& center, double radius);

    double outerRingAngle_ = 0.0;
    double innerRingAngle_ = 0.0;
    double corePulse_ = 0.0;
    double pulseStep_ = 0.04;
    std::vector<double> waveHeights_;

    QLineEdit* commandInput_ = nullptr;
    QLabel* statusHudLabel_ = nullptr;
    QLabel* systemTelemetryLabel_ = nullptr;
    QTimer* animationTimer_ = nullptr;
};

} // namespace nexus::ui::widgets
