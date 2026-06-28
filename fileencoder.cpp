#include "fileencoder.h"
#include <QAtomicInt>
#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QDirIterator>

FileEncoder::FileEncoder(QObject *parent)
    : QObject{parent}
{}

void FileEncoder::setSettings(const Settings &settings)
{
    m_settings = settings;
}

void FileEncoder::pause()
{
    m_pauseFlag.fetchAndStoreOrdered(1);
}

void FileEncoder::stop()
{
    m_stopFlag.fetchAndStoreOrdered(1);
    m_pauseFlag.fetchAndStoreOrdered(0);
    m_pauseCondition.wakeAll(); /////////////////////////
}

void FileEncoder::resume()
{
    m_pauseFlag.fetchAndStoreOrdered(0);
    m_pauseCondition.wakeAll();
}

bool FileEncoder::encodeFile(const QString &inputPath, const QString &outputPath)
{
    QString realOutput;

    (outputPath == inputPath) ? realOutput = inputPath + ".tmp" : realOutput = outputPath;

    QFile inputFile(inputPath);
    QFile outputFile(realOutput);

    if (!inputFile.open(QIODevice::ReadOnly)){
        emit errorOccurred("Не удалось открыть файл для чтения.");
        return false;
    }

    if (!outputFile.open(QIODevice::WriteOnly)){
        emit errorOccurred("Не удалось записать файл.");
        return false;
    }


    uint8_t key[8];
    for (int i = 0; i < 8; ++i)
        key[i] = static_cast<uint8_t>(m_settings.xorKey >> (56 - i*8) & 0xFF);


    int64_t processed = 0;
    while(!inputFile.atEnd())
    {
        if (m_stopFlag.loadAcquire()) {
            inputFile.close();
            outputFile.close();

            return false;
        }

        if (m_pauseFlag.loadAcquire()) {
            QMutexLocker lock(&m_pauseMutex);

            while (m_pauseFlag.loadAcquire() && !m_stopFlag.loadAcquire())
                m_pauseCondition.wait(&m_pauseMutex, 200); ////кринж переделай

            if (m_stopFlag.loadAcquire()) {
                inputFile.close();
                outputFile.close();
                outputFile.remove();
                return false;
            }
        }

        const int chunk = 1024 * 1024;
        QByteArray buf = inputFile.read(chunk);

        if (buf.isEmpty()) break;

        int j = 0;
        for (int i = 0; i < buf.size(); ++i)
            buf[i] ^= static_cast<char>(key [j++ % 8]);

        outputFile.write(buf);
        processed += buf.size();

        if (inputFile.size() > 0)
            emit progressChanged(static_cast<int>(processed * 100 / inputFile.size()));
    }

    inputFile.close();
    outputFile.close();

    if (outputPath == inputPath) {
        QFile::remove(inputPath);
        QFile::rename(realOutput, inputPath);
    }

    return true;

}

QString FileEncoder::solveNameConflict (const QString &dir, const QString &fileName)
{
    QString path = dir + "/" + fileName;

    if (!QFile::exists(path) || m_settings.overwriteOnConflict) return path;

    if (m_settings.inputPath == m_settings.outputPath && m_settings.deleteInputFiles) return path;

    QFileInfo file(fileName);

    QString name = file.fileName(); //base+suffix
    QString base = file.baseName();
    QString suffix = file.completeSuffix();

    QString newName = name;
    uint i = 0;

    do { newName = dir + "/" + base + "_" + QString::number(++i) + "." + suffix; }
    while(QFile::exists(newName));

    return newName;
}

void FileEncoder::process()
{
    m_stopFlag.fetchAndStoreOrdered(0);
    m_pauseFlag.fetchAndStoreOrdered(0);

    QDir inputDir (m_settings.inputPath);

    if (!inputDir.exists()) {
        emit errorOccurred("Папка не найдена.");

        emit finished();
        return;
    }

    if (!QDir().mkpath(m_settings.outputPath)) {
        emit errorOccurred("Не удалось создать папку.");
        emit finished();
        return;
    }

    QSet<QString> files;
    for (const QString &mask : m_settings.fileMask)
    {
        QDirIterator iter (m_settings.inputPath,
                          QStringList() << mask.trimmed(),
                          QDir:: Files,QDirIterator::Subdirectories);

        while (iter.hasNext()) {
            QString f = iter.next();
            files.insert(f);
        }
    }

    if (files.isEmpty()) {
        emit statusChanged("Файлы не найдены.");
        emit finished();
        emit progressChanged(0);
        return;
    }

    emit statusChanged(QString("Найдено файлов: %1").arg(files.size()));



    for (const QString &file : files)
    {
        if (m_stopFlag.loadAcquire()) break;

        QFileInfo f(file);
        emit encryptionStarted();
        emit statusChanged("Обработка...");
        emit progressChanged(0);

        QString outputPath;

        outputPath = solveNameConflict(m_settings.outputPath, f.fileName());

        bool ok = encodeFile(file, outputPath);
        emit encryptionFinished(f.fileName(), ok);

        if (ok && m_settings.deleteInputFiles && !(m_settings.inputPath == m_settings.outputPath))
            QFile::remove(file);

     }

    emit statusChanged(m_stopFlag.loadAcquire() ? "Обработка остановлена." : "Готово!");
    emit finished();
}










