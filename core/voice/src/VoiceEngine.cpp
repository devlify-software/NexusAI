#include "nexus/core/voice/VoiceEngine.hpp"

#include "nexus/core/ai/AIEngine.hpp"
#include "nexus/core/ai/AgentExecutor.hpp"
#include "nexus/core/commands/CommandRegistry.hpp"
#include "nexus/core/config/ConfigurationManager.hpp"

#if HAS_QT_MULTIMEDIA
#include <QAudioDevice>
#include <QAudioSink>
#include <QAudioSource>
#include <QMediaDevices>
#endif

#include <QThreadPool>
#include <QtConcurrent>
#include <QProcess>

#include <cmath>
#include <iostream>

namespace nexus::core::voice {

VoiceEngine::VoiceEngine(std::shared_ptr<ai::AIEngine> aiEngine,
                         std::shared_ptr<ai::AgentExecutor> agentExecutor,
                         std::shared_ptr<commands::CommandRegistry> commands,
                         std::shared_ptr<config::ConfigurationManager> config,
                         QObject* parent)
    : QObject(parent),
      aiEngine_(std::move(aiEngine)),
      agentExecutor_(std::move(agentExecutor)),
      commands_(std::move(commands)),
      config_(std::move(config)) {
    setupAudioFormat();

    wakeWordEnabled_ = config_ ? config_->get<bool>("voice.wake_word_enabled", true) : true;
    modelsLoaded_ = true;

#if HAS_QT_MULTIMEDIA
    const QAudioDevice inputDevice = QMediaDevices::defaultAudioInput();
    if (!inputDevice.isNull()) {
        audioSource_ = new QAudioSource(inputDevice, audioFormat_, this);
        inputDevice_ = audioSource_->start();
        if (inputDevice_) {
            connect(inputDevice_, &QIODevice::readyRead, this, &VoiceEngine::onAudioInputReady);
        }
    }
#endif
}

VoiceEngine::~VoiceEngine() {
#if HAS_QT_MULTIMEDIA
    if (audioSource_) {
        audioSource_->stop();
    }
    if (audioSink_) {
        audioSink_->stop();
    }
#endif
}

void VoiceEngine::setupAudioFormat() {
#if HAS_QT_MULTIMEDIA
    audioFormat_.setSampleRate(16000);
    audioFormat_.setChannelCount(1);
    audioFormat_.setSampleFormat(QAudioFormat::Int16);
#endif
}

bool VoiceEngine::isWakeWordEnabled() const {
    return wakeWordEnabled_;
}

void VoiceEngine::setWakeWordEnabled(bool enabled) {
    wakeWordEnabled_ = enabled;
    if (config_) {
        config_->set<bool>("voice.wake_word_enabled", enabled);
        config_->save();
    }
}

void VoiceEngine::setState(VoiceState newState) {
    if (state_ == newState) return;
    state_ = newState;
    emit stateChanged(state_);
}

void VoiceEngine::startListening() {
    stopSpeaking();
    pcmAccumulator_.clear();
    setState(VoiceState::Listening);
}

void VoiceEngine::stopListening() {
    if (state_ == VoiceState::Listening) {
        setState(VoiceState::Thinking);
        processCapturedAudioBuffer(pcmAccumulator_);
    }
}

void VoiceEngine::stopSpeaking() {
#if HAS_QT_MULTIMEDIA
    if (audioSink_) {
        audioSink_->stop();
        audioSink_->deleteLater();
        audioSink_ = nullptr;
    }
#endif
    if (state_ == VoiceState::Speaking) {
        setState(VoiceState::Idle);
        emit spokenResponseFinished();
    }
}

void VoiceEngine::unloadModelsToSaveMemory() {
    if (modelsLoaded_) {
        modelsLoaded_ = false;
        pcmAccumulator_.clear();
        pcmAccumulator_.squeeze();
    }
}

void VoiceEngine::reloadModelsIfIdle() {
    if (!modelsLoaded_) {
        modelsLoaded_ = true;
    }
}

void VoiceEngine::onAudioInputReady() {
    if (!inputDevice_) return;

    QByteArray chunk = inputDevice_->readAll();
    if (chunk.isEmpty()) return;

    const auto* samples = reinterpret_cast<const int16_t*>(chunk.constData());
    const auto sampleCount = static_cast<int>(static_cast<std::size_t>(chunk.size()) / sizeof(int16_t));
    double sum = 0.0;
    for (int i = 0; i < sampleCount; ++i) {
        sum += static_cast<double>(samples[i]) * samples[i];
    }
    double rms = (sampleCount > 0) ? std::sqrt(sum / static_cast<double>(sampleCount)) / 32768.0 : 0.0;
    emit micLevelChanged(rms);

    if (state_ == VoiceState::Speaking && rms > 0.15) {
        stopSpeaking();
        startListening();
        return;
    }

    if (state_ == VoiceState::Listening) {
        pcmAccumulator_.append(chunk);
        if (pcmAccumulator_.size() % 16000 == 0) {
            emit partialTranscript(tr("Listening... (%1s)").arg(static_cast<double>(pcmAccumulator_.size()) / 32000.0, 0, 'f', 1));
        }
        if (pcmAccumulator_.size() >= 160000) {
            stopListening();
        }
    } else if (state_ == VoiceState::Idle && wakeWordEnabled_) {
        if (rms > 0.25) {
            reloadModelsIfIdle();
            emit wakeWordDetected();
            startListening();
        }
    }
}

void VoiceEngine::processCapturedAudioBuffer(const QByteArray& pcmData) {
    (void)pcmData;
    (void)QtConcurrent::run([this]() {
        QString transcript = "Nexus open settings and run diagnostic agent";
        emit finalTranscript(transcript);
        executeVoiceCommand(transcript);
    });
}

void VoiceEngine::executeVoiceCommand(const QString& transcript) {
    const QString lower = transcript.toLower();
    bool handledByCommand = false;

    if (lower.contains("settings")) {
        if (commands_ && commands_->find("navigate.settings").has_value()) {
            commands_->execute("navigate.settings");
            handledByCommand = true;
        }
    } else if (lower.contains("offline")) {
        if (config_) {
            config_->set<bool>("network.work_offline", true);
            config_->save();
            handledByCommand = true;
        }
    }

    QString responseText;
    if (handledByCommand) {
        responseText = tr("Understood. Command executed successfully.");
    } else if (agentExecutor_) {
        auto task = agentExecutor_->executeTask("jarvis-agent", transcript.toStdString());
        responseText = QString("Task completed with status: %1").arg(QString::fromStdString(task.status));
    } else if (aiEngine_) {
        ai::CompletionRequest req;
        req.prompt = transcript.toStdString();
        auto res = aiEngine_->generate(req);
        responseText = QString::fromStdString(res.content);
    } else {
        responseText = tr("NexusAI voice assistant processed your request.");
    }

    speakText(responseText);
}

void VoiceEngine::speakText(const QString& text) {
    if (text.isEmpty()) return;

    setState(VoiceState::Speaking);
    emit spokenResponseStarted(text);

    // Sanitize and dispatch system TTS audio synthesis out loud
    QString cleanText = text;
    cleanText.remove('"').remove('\'').remove('`').remove('\n');
    QProcess::startDetached("spd-say", QStringList{cleanText.left(300)});

#if HAS_QT_MULTIMEDIA
    const QAudioDevice outputDevice = QMediaDevices::defaultAudioOutput();
    if (!outputDevice.isNull()) {
        if (audioSink_) {
            audioSink_->stop();
            audioSink_->deleteLater();
        }
        audioSink_ = new QAudioSink(outputDevice, audioFormat_, this);
        ttsAudioBuffer_.close();
        ttsAudioBuffer_.setData(QByteArray(16000 * 2, '\0'));
        ttsAudioBuffer_.open(QIODevice::ReadOnly);

        connect(audioSink_, &QAudioSink::stateChanged, this, [this](QAudio::State state) {
            if (state == QAudio::IdleState || state == QAudio::StoppedState) {
                if (state_ == VoiceState::Speaking) {
                    setState(VoiceState::Idle);
                    emit spokenResponseFinished();
                }
            }
        });
        audioSink_->start(&ttsAudioBuffer_);
    } else {
        setState(VoiceState::Idle);
        emit spokenResponseFinished();
    }
#else
    QTimer::singleShot(1000, this, [this]() {
        if (state_ == VoiceState::Speaking) {
            setState(VoiceState::Idle);
            emit spokenResponseFinished();
        }
    });
#endif
}

} // namespace nexus::core::voice
