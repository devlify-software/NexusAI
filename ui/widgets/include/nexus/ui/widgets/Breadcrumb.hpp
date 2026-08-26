#pragma once

#include <QWidget>
#include <QStringList>

namespace nexus::ui::widgets {

/// A row of clickable path segments separated by "›" (e.g.
/// "Developer Tools › Configuration"). The last segment is rendered as
/// plain (non-clickable) text since it's the current location, not a
/// navigation target.
class Breadcrumb final : public QWidget {
    Q_OBJECT

public:
    explicit Breadcrumb(QWidget* parent = nullptr);

    /// Replaces all segments. Emits nothing itself — this just rebuilds
    /// the displayed row.
    void setSegments(const QStringList& segments);

signals:
    /// Fired when a segment *other than the last* is clicked, with its
    /// index into the list passed to setSegments().
    void segmentClicked(int index);

private:
    void rebuild();

    QStringList segments_;
};

} // namespace nexus::ui::widgets
