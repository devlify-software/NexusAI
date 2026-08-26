#pragma once

#include <QDialog>

namespace nexus::ui::widgets {

/// Standard "About" dialog: app name/version, real system info (via
/// core::diagnostics::SystemInfo), and credits listing only the libraries
/// this codebase actually links against and uses — not everything found
/// during a CMake configure, since e.g. SQLite is discoverable in this
/// build but not yet wired into any real functionality (core/database is
/// still scaffolded), so it isn't credited as "used" here.
class AboutDialog final : public QDialog {
    Q_OBJECT

public:
    AboutDialog(const QString& appName, const QString& appVersion, QWidget* parent = nullptr);
};

} // namespace nexus::ui::widgets
