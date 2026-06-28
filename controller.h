#ifndef Controller_H
#define Controller_H

#include <QObject>
#include <QThread>
#include <QTimer>
#include "fileencoder.h"

class Controller : public QObject
{
    Q_OBJECT

    Q_PROPERTY (bool running READ isRunning NOTIFY runningChanged)
    Q_PROPERTY (bool paused READ isPaused NOTIFY pausedChanged)
    Q_PROPERTY (int progress READ progress WRITE setProgress NOTIFY progressChanged)
    Q_PROPERTY (QString status READ status WRITE setStatus NOTIFY statusChanged)

public:
    explicit Controller(QObject *parent = nullptr);
    ~Controller();

    bool isRunning() const;
    bool isPaused() const;
    int progress() const;
    QString status() const;

    Q_INVOKABLE void start (
        const QString &masks,
        const QString &inputPath,
        const QString &outputPath,
        const QString &xorKey,
        bool deleteInput,
        bool overwrite,
        bool useTimer,
        int seconds
        );

    Q_INVOKABLE void stop();
    Q_INVOKABLE void onPaused();
    Q_INVOKABLE QString urlToNativePath(const QString &urlStr) const;

signals:

    void runningChanged();
    void pausedChanged();
    void progressChanged();
    void statusChanged();
    ////////log message??

private slots:
    void onFinished ();
    void setProgress (int p);
    void setStatus (const QString &message);
    void onEncryptionStarted ();
    void onEncryptionFinished();
    void onErrorOccurred (const QString &message);
    void onTimer();

    /////////////////

private:
    void startProccessing();

    QThread *m_thread = nullptr;
    FileEncoder *m_encoder = nullptr;
    QTimer *m_timer = nullptr;


    bool m_running = false;
    bool m_paused = false;
    bool m_useTimer = false;
    int m_timerSec = 0;
    int m_progress = 0;
    QString m_status = "Готов к работе.";
    FileEncoder::Settings m_lastSettings;
};

#endif // Controller_H
