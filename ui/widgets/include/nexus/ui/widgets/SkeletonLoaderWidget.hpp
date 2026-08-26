#pragma once

#include <QWidget>
#include <QTimer>

namespace nexus::ui::widgets {

class SkeletonLoaderWidget final : public QWidget {
    Q_OBJECT

public:
    enum class SkeletonType {
        CardList,
        TextRows,
        DashboardGrid
    };

    explicit SkeletonLoaderWidget(SkeletonType type = SkeletonType::CardList, QWidget* parent = nullptr);
    ~SkeletonLoaderWidget() override = default;

    void setShimmerSpeed(int intervalMs);

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    SkeletonType type_;
    QTimer timer_;
    double shimmerOffset_ = 0.0;
};

} // namespace nexus::ui::widgets
