/*
    SPDX-FileCopyrightText: 2019 Alexander Potashev <aspotashev@gmail.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "helpers.h"

#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <QTest>
#include <QTextStream>

#include "base/taskview.h"
#include "model/task.h"

class TemporaryFileDeleter : public QObject
{
public:
    explicit TemporaryFileDeleter(QObject *parent, QString fileName)
        : QObject(parent)
        , m_fileName(std::move(fileName))
    {
    }

    ~TemporaryFileDeleter() override
    {
        QFile::remove(m_fileName);
    }

private:
    QString m_fileName;
};

void isolateTestEnvironment()
{
    static const QTemporaryDir home;
    if (!home.isValid()) {
        qFatal("failed to create a temporary home directory: %s", qPrintable(home.errorString()));
    }

    // Test mode alone is not enough: it uses ~/.qttest, which is inside the real home directory
    // and keeps the files of one test run for the next one.
    const QByteArray homePath = QFile::encodeName(home.path());
    qputenv("HOME", homePath);
    qputenv("XDG_CONFIG_HOME", QByteArray(homePath + "/config"));
    qputenv("XDG_DATA_HOME", QByteArray(homePath + "/data"));
    qputenv("XDG_CACHE_HOME", QByteArray(homePath + "/cache"));
    qputenv("XDG_STATE_HOME", QByteArray(homePath + "/state"));

    // The variables above have no effect on Windows, where test mode is what
    // separates the test from the real settings.
    QStandardPaths::setTestModeEnabled(true);

    // A socket that does not exist. On the session bus of a running desktop,
    // a tray icon created by a test would show up in the panel.
    qputenv("DBUS_SESSION_BUS_ADDRESS", QByteArray("unix:path=" + homePath + "/no-such-bus"));

#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
    if (!qEnvironmentVariableIsSet("QT_QPA_PLATFORM")) {
        qputenv("QT_QPA_PLATFORM", "offscreen");
    }
#endif
}

QUrl copyFixture(QObject *parent, const QString &name)
{
    QFile source(QFINDTESTDATA(QStringLiteral("data/") + name));
    const QUrl url = createTempFile(parent);
    QFile copy(url.toLocalFile());
    if (url.isEmpty() || !source.open(QFile::ReadOnly) || !copy.open(QFile::WriteOnly)) {
        return {};
    }

    const QByteArray content = source.readAll();
    return copy.write(content) == content.size() ? url : QUrl();
}

QUrl createTempFile(QObject *parent)
{
    auto *file = new QTemporaryFile();
    if (!file->open()) {
        delete file;
        return {};
    }
    const QString &fileName = file->fileName();
    // We have to destroy the QTemporaryFile here because
    // otherwise on Windows it will block the file, so that
    // the code being tested (e.g. TimeTrackerStorage::save())
    // will not be able to access it.
    delete file;

    // Schedule removal of the file after the current unit test ends.
    new TemporaryFileDeleter(parent, fileName);

    return QUrl::fromLocalFile(fileName);
}

TaskView *createTaskView(QObject *parent, bool simpleTree)
{
    auto *taskView = new TaskView();

    QUrl icsFile = createTempFile(parent);
    if (icsFile.isEmpty()) {
        delete taskView;
        return nullptr;
    }

    taskView->load(icsFile);

    if (simpleTree) {
        Task *task1 = taskView->addTask(QStringLiteral("1"));
        Task *task2 = taskView->addTask(QStringLiteral("2"), QString(), 0, 0, QVector<int>(0, 0), task1);
        Task *task3 = taskView->addTask(QStringLiteral("3"));

        task1->changeTime(5, taskView->storage()->eventsModel()); // add 5 minutes
        task2->changeTime(3, taskView->storage()->eventsModel()); // add 3 minutes
        task3->changeTime(7, taskView->storage()->eventsModel()); // add 7 minutes
    }

    return taskView;
}

QString readTextFile(const QString &path)
{
    QFile file(path);
    if (!file.open(QFile::ReadOnly | QFile::Text)) {
        qFatal("failed to open file: %s", path.toUtf8().constData());
    }

    QTextStream in(&file);
    return in.readAll();
}
