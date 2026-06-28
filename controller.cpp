#include "controller.h"
#include <iostream>
#include <QRegularExpression>
#include <QUrl>

Controller::Controller(QObject *parent)
    : QObject{parent}
{
    m_timer = new QTimer(this);
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, &Controller::onTimer);
}

Controller::~Controller()
{
    if (m_thread && m_thread->isRunning()) {
        if (m_encoder)
            m_encoder->stop();
        m_thread->quit();
        m_thread->wait(3000);
    }
}

bool Controller::isRunning() const
{
    return m_running;
}

bool Controller::isPaused() const
{
    return m_paused;
}

int Controller::progress() const
{
    return m_progress;
}

QString Controller::status() const
{
    return m_status;
}

void Controller::start(
    const QString &mask,
    const QString &inputPath,
    const QString &outputPath,
    const QString &xorKey,
    bool deleteInput,
    bool overwrite,
    bool useTimer,
    int seconds)
{
    if (m_running) return;

    FileEncoder::Settings settings;
    settings.fileMask = mask.split(QRegularExpression("[\\s,]+"), Qt::SkipEmptyParts);

    if (settings.fileMask.isEmpty())
        settings.fileMask << "*";

    settings.inputPath = inputPath;
    settings.outputPath = outputPath;
    settings.deleteInputFiles = deleteInput;
    settings.overwriteOnConflict = overwrite;

    QString keyString = xorKey.trimmed().toUpper();
    while (keyString.length() < 16) keyString.prepend('0');

    bool ok = false;
    settings.xorKey = keyString.toULongLong(&ok, 16);
    if (!ok) {
        return;
    }

    m_lastSettings = settings;
    m_useTimer = useTimer;
    m_timerSec = seconds;

    startProccessing ();

}


QString Controller::urlToNativePath(const QString &urlStr) const
{
    // file:///C:/path -> C:/path
    return QUrl(urlStr).toLocalFile();
}

void Controller::stop()
{
    m_useTimer = false;
    m_timer->stop();

    if (m_thread && m_thread->isRunning())
        m_encoder->stop();
    else {
        m_running = false;
        m_paused = false;
        emit pausedChanged();
        emit runningChanged();
        setStatus("Остановлено.");
    }
}

void Controller::onFinished()
{
    m_paused = false;
    emit pausedChanged();

    if (m_useTimer) {
        setStatus(QString("Следующий запуск через %1 сек...").arg(m_timerSec));
        m_timer->start (m_timerSec * 1000);
    } else {
        m_running = false;
        emit runningChanged();
    }
}

void Controller::setProgress(int p)
{
    if (m_progress == p) return;
    else m_progress = p;
    emit progressChanged();
}

void Controller::setStatus(const QString &message)
{
    if (m_status == message) return;
    else m_status = message;
    emit statusChanged();
}

void Controller::onEncryptionStarted()
{
    setProgress(0);
    emit progressChanged();
    std::cout << "Обрабатываем...";
}

void Controller::onEncryptionFinished()
{
    qDebug() << "Шифрование завершено!";
}

void Controller::onErrorOccurred(const QString &message)
{
    qDebug() << "Ошибка!!!!";
    setStatus(message);
    setProgress(0);
}

void Controller::onTimer()
{
    if (!m_running || !m_useTimer) return;
    startProccessing();
}

void Controller::onPaused()
{
    if (!m_running) return;

    if (!m_paused && m_timer->isActive()) {
        m_timer->stop();
        m_paused = true;
        emit pausedChanged();
        setStatus("Обработка приостановлена.");
        qDebug() << "Обработка приостановлена.";
        return;
    }

    if (m_paused && !m_encoder) {
        m_timer->start(m_timerSec * 1000);
        m_paused = false;
        setStatus(QString("Следующий запуск через %1 сек...").arg(m_timerSec));
        emit pausedChanged();
        return;
    }


    if (!m_paused) {
        m_encoder->pause();
        m_paused = true;
        setStatus("Обработка приостановлена.");
        qDebug() << "Обработка приостановлена.";
    } else {
        m_encoder->resume();
        m_paused = false;
        m_status = "Продолжаем обработку...";
        qDebug() << "Продолжаем обработку...";
    }

    emit pausedChanged();

}


void Controller::startProccessing()
{
    if (m_thread) {
        m_thread->quit();
        m_thread->wait();
        m_thread = nullptr;
        m_encoder =  nullptr;
    }

    m_progress = 0;
    m_status = "Запуск обработки...";
    emit progressChanged();
    emit statusChanged();

    m_thread = new QThread(this);
    m_encoder = new FileEncoder();
    m_encoder->setSettings(m_lastSettings);
    m_encoder->moveToThread(m_thread);

    connect (m_thread, &QThread::started, m_encoder, &FileEncoder::process);
    connect (m_encoder, &FileEncoder::progressChanged, this, &Controller::setProgress);
    connect (m_encoder,  &FileEncoder::statusChanged, this, &Controller::setStatus);
    connect (m_encoder, &FileEncoder::encryptionStarted, this, &Controller::onEncryptionStarted);
    connect (m_encoder, &FileEncoder::encryptionFinished, this, &Controller::onEncryptionFinished);
    connect (m_encoder, &FileEncoder::errorOccurred, this, &Controller::onErrorOccurred);
    connect (m_encoder, &FileEncoder::finished, this, &Controller::onFinished);
    connect (m_encoder, &FileEncoder::finished, m_thread, &QThread::quit);
    connect (m_thread, &QThread::finished, m_encoder, &QObject::deleteLater);

    connect (m_thread, &QThread::finished, this, [this](){m_encoder = nullptr;});

    m_running = true;
    m_paused = false;
    emit runningChanged();
    emit pausedChanged();

    m_thread->start();
    qDebug() << "Запуск обработки...";
}












