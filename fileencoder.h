#ifndef FILEENCODER_H
#define FILEENCODER_H

#include <QObject>
#include <QWaitCondition>
#include <QMutex>

class FileEncoder : public QObject
{
    Q_OBJECT

public:
    explicit FileEncoder (QObject *parent = nullptr);

    struct Settings {
        QStringList fileMask;
        QString inputPath;
        QString outputPath;
        uint64_t xorKey = 0;
        bool deleteInputFiles = false;
        bool overwriteOnConflict = true;
        //посмотри что там по заданию
    };

    void setSettings (const Settings &settings);
    void pause();
    void stop();
    void resume();

signals:
    void statusChanged (const QString &str);
    void encryptionStarted();
    void encryptionFinished (QString fileName, bool ok);
    void errorOccurred (const QString &message);
    void finished();
    void progressChanged (int percent);

public slots:
    void process();

private:
    bool encodeFile (const QString &inPath, const QString &outPath);
    QString solveNameConflict (const QString &dir, const QString &fileName);

    Settings m_settings;
    QAtomicInt m_pauseFlag = 0;
    QAtomicInt m_stopFlag = 0;
    QWaitCondition m_pauseCondition;
    QMutex m_pauseMutex;
};

#endif // FILEENCODER_H
