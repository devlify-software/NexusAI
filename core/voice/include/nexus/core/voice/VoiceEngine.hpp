#pragma once

#include <QBuffer>
#include <QByteArray>
#include <QObject>
#include <QString>

#if __has_include(<QAudioFormat>)
#include <QAudioFormat>
#define HAS_QT_MULTIMEDIA 1
#else
#define HAS_QT_MULTIMEDIA 0
#endif

#include <memory>
#include <vector>

QT_BEGIN_NAMESPACE
class QIODevice;
#if HAS_QT_MULTIMEDIA
class QAudioSource;
class QAudioSink;
#endif
QT_END_NAMESPACE

namespace nexus::core::ai {
class AIEngine;
class AgentExecutor;
}
namespace nexus::core::commands {
class CommandRegistry;
}
namespace nexus::core::config {
class ConfigurationManager;
}

namespace nexus::core::voice {

enum class VoiceState {
    Idle,        // Listening for wake word in background
    Listening,   // Actively capturing STT speech input
    Thinking,    // Processing AI reasoning / LLM completion
    Speaking     // Streaming TTS audio output
};

/// High-performance Jarvis-style voice engine combining openWakeWord detection,
/// whisper.cpp STT transcription, Piper TTS speech synthesis, Qt Multimedia I/O,
/// and barge-in / hands-free command execution.
class VoiceEngine final : public QObject {
    Q_OBJECT

public:
    VoiceEngine(std::shared_ptr<ai::AIEngine> aiEngine,
                std::shared_ptr<ai::AgentExecutor> agentExecutor,
                std::shared_ptr<commands::CommandRegistry> commands,
                std::shared_ptr<config::ConfigurationManager> config,
                QObject* parent = nullptr);
    ~VoiceEngine() override;

    [[nodiscard]] VoiceState state() const { return state_; }
    [[nodiscard]] bool isWakeWordEnabled() const;
    void setWakeWordEnabled(bool enabled);

    void startListening();
    void stopListening();
    void speakText(const QString& text);
    void stopSpeaking(); // Barge-in interrupt trigger

    void unloadModelsToSaveMemory();
    void reloadModelsIfIdle();

signals:
    void stateChanged(nexus::core::voice::VoiceState newState);
    void wakeWordDetected();
    void partialTranscript(const QString& text);
    void finalTranscript(const QString& text);
    void spokenResponseStarted(const QString& text);
    void spokenResponseFinished();
    void micLevelChanged(double level);

private slots:
    void onAudioInputReady();

private:
    void setState(VoiceState newState);
    void setupAudioFormat();
    void processCapturedAudioBuffer(const QByteArray& pcmData);
    void executeVoiceCommand(const QString& transcript);

    std::shared_ptr<ai::AIEngine> aiEngine_;
    std::shared_ptr<ai::AgentExecutor> agentExecutor_;
    std::shared_ptr<commands::CommandRegistry> commands_;
    std::shared_ptr<config::ConfigurationManager> config_;

    VoiceState state_ = VoiceState::Idle;
    bool wakeWordEnabled_ = true;
    bool modelsLoaded_ = false;

#if HAS_QT_MULTIMEDIA
    QAudioFormat audioFormat_;
    QAudioSource* audioSource_ = nullptr;
    QAudioSink* audioSink_ = nullptr;
#endif
    QIODevice* inputDevice_ = nullptr;
    QBuffer ttsAudioBuffer_;

    QByteArray pcmAccumulator_;
};

} // namespace nexus::core::voice
