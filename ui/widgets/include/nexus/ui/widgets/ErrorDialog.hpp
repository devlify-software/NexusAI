#pragma once

#include <QDialog>

#include <functional>

QT_BEGIN_NAMESPACE
class QPlainTextEdit;
class QPushButton;
QT_END_NAMESPACE

namespace nexus::ui::widgets {

/// A friendlier alternative to a bare QMessageBox for error reporting:
/// a short human-readable message up front, technical details (exception
/// text, etc.) hidden behind a "Show Details" toggle rather than always
/// shown, a "Copy Error" button, and an optional "Retry" button when the
/// caller supplies a retry action.
///
/// What this does NOT include, on purpose: crash reporting (there's no
/// backend to send a report to — a "Send Report" button that goes nowhere
/// would be worse than not having one) or a "Safe Continue" mode distinct
/// from just closing the dialog (a modal dialog with only Close/Retry/Copy
/// already lets the user continue safely — there's no separate mechanism
/// needed for that).
class ErrorDialog final : public QDialog {
    Q_OBJECT

public:
    ErrorDialog(const QString& title, const QString& friendlyMessage,
               const QString& technicalDetails = QString(), QWidget* parent = nullptr);

    /// If set, shows a "Retry" button; clicking it emits retryRequested(),
    /// invokes `callback`, and closes the dialog.
    void setRetryCallback(std::function<void()> callback);

    /// A short actionable hint shown below the message (e.g. "Check that
    /// the file still exists and try again."). Optional.
    void setSuggestion(const QString& suggestion);

    /// Convenience for the common case: build, show modally, and discard.
    /// Blocks until the user closes it (same as QMessageBox::critical).
    static void showError(QWidget* parent, const QString& title, const QString& friendlyMessage,
                         const QString& technicalDetails = QString(),
                         const QString& suggestion = QString(),
                         std::function<void()> retryCallback = {});

signals:
    void retryRequested();

private slots:
    void onToggleDetails();
    void onCopyError();
    void onRetry();

private:
    QString friendlyMessage_;
    QString technicalDetails_;
    QString title_;

    QPlainTextEdit* detailsView_ = nullptr;
    QPushButton* detailsToggle_ = nullptr;
    QPushButton* retryButton_ = nullptr;
    std::function<void()> retryCallback_;
};

} // namespace nexus::ui::widgets
