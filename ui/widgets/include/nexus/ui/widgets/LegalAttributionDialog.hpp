#pragma once

#include <QDialog>

namespace nexus::ui::widgets {

class LegalAttributionDialog : public QDialog {
    Q_OBJECT

public:
    explicit LegalAttributionDialog(QWidget* parent = nullptr);
    ~LegalAttributionDialog() override = default;

private:
    void setupUi();
};

} // namespace nexus::ui::widgets
