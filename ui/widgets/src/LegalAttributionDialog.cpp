#include "nexus/ui/widgets/LegalAttributionDialog.hpp"

#include <QVBoxLayout>
#include <QTabWidget>
#include <QTextEdit>
#include <QPushButton>
#include <QLabel>

namespace nexus::ui::widgets {

LegalAttributionDialog::LegalAttributionDialog(QWidget* parent) : QDialog(parent) {
    setWindowTitle(tr("NexusAI — Third-Party Licenses, LGPL & Data Privacy"));
    resize(700, 500);
    setupUi();
}

void LegalAttributionDialog::setupUi() {
    auto* mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(16, 16, 16, 16);

    auto* tabs = new QTabWidget(this);

    // Tab 1: LGPL & Qt Dynamic Linking Compliance
    auto* qtText = new QTextEdit(tabs);
    qtText->setReadOnly(true);
    qtText->setHtml(tr(
        "<h3>Qt Framework (LGPL v3 / GPL v3)</h3>"
        "<p>NexusAI is dynamically linked against the Qt6 runtime libraries under the GNU Lesser General Public License (LGPL) v3.</p>"
        "<p>Users are free to modify or replace the Qt shared libraries (e.g., <code>libQt6Core.so</code>, <code>Qt6Core.dll</code>) "
        "provided with this distribution. Source code for Qt can be obtained from <a href='https://www.qt.io'>https://www.qt.io</a>.</p>"
    ));
    tabs->addTab(qtText, tr("Qt LGPL Compliance"));

    // Tab 2: AI & Audio Engines (whisper.cpp, Piper, openWakeWord)
    auto* aiText = new QTextEdit(tabs);
    aiText->setReadOnly(true);
    aiText->setHtml(tr(
        "<h3>Third-Party Open Source Libraries</h3>"
        "<ul>"
        "<li><b>whisper.cpp</b> — MIT License (c) 2023 Georgi Gerganov</li>"
        "<li><b>Piper TTS Engine</b> — MIT License (c) 2023 Nabu Casa</li>"
        "<li><b>openWakeWord</b> — Apache License 2.0 (c) 2023 David Scripka</li>"
        "<li><b>nlohmann/json</b> — MIT License (c) 2013-2024 Niels Lohmann</li>"
        "<li><b>SQLite3</b> — Public Domain / Unlicense</li>"
        "</ul>"
    ));
    tabs->addTab(aiText, tr("AI & Audio Libraries"));

    // Tab 3: Data Privacy & Security Policy
    auto* privacyText = new QTextEdit(tabs);
    privacyText->setReadOnly(true);
    privacyText->setHtml(tr(
        "<h3>Data Handling & Privacy Commitment</h3>"
        "<p><b>100% Offline-First Privacy:</b> NexusAI performs voice wake detection, speech recognition, TTS generation, "
        "document search, and local Ollama inference entirely on your local machine.</p>"
        "<p><b>Local Credentials Storage:</b> API keys and secrets are encrypted in your OS Credential Manager "
        "(macOS Keychain, Linux Secret Service, Windows Credential Vault).</p>"
        "<p><b>Zero Telemetry:</b> NexusAI does not collect or transmit user prompts, voice recordings, or workspace files to remote servers without explicit user approval.</p>"
    ));
    tabs->addTab(privacyText, tr("Privacy & Security Policy"));

    mainLayout->addWidget(tabs, 1);

    auto* closeBtn = new QPushButton(tr("Close"), this);
    connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
    mainLayout->addWidget(closeBtn, 0, Qt::AlignRight);
}

} // namespace nexus::ui::widgets
