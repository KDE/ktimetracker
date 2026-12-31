/*
    SPDX-FileCopyrightText: 2026 Kristen McWilliam

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include <QTest>

#include "base/taskview.h"
#include "base/timetrackerstorage.h"
#include "helpers.h"
#include "model/eventsmodel.h"
#include "model/task.h"
#include "model/tasksmodel.h"

/*!
 * \internal
 * \class CompatibilityTest
 * \inmodule KTimeTracker
 * \brief Loads and saves files from earlier versions, damaged files, and files
 * shared with other programs.
 *
 * QEXPECT_FAIL marks known bugs. Fixing one makes its test report an
 * unexpected pass, and the mark has to go.
 */
class CompatibilityTest : public QObject
{
    Q_OBJECT

public:
    static void initMain()
    {
        isolateTestEnvironment();
    }

private Q_SLOTS:
    void testLoad_data();
    void testLoad();
    void testSaveAndReload_data();
    void testSaveAndReload();
    void testTotalWithoutEvents();
    void testEventWithoutDuration();
    void testNegativeEventDoesNotStartTimer();
    void testOrphanedParent();
    void testMalformedFileIsReported();
    void testMalformedFileIsNotOverwritten();
    void testForeignContentSurvives_data();
    void testForeignContentSurvives();
};

/*! Returns every task as "parent/task=minutes", sorted. */
static QStringList describeTasks(TimeTrackerStorage &storage)
{
    QStringList result;
    for (const Task *task : storage.tasksModel()->getAllTasks()) {
        result << QStringLiteral("%1=%2").arg(task->fullName()).arg(task->time());
    }
    result.sort();
    return result;
}

static Task *findTask(TimeTrackerStorage &storage, const QString &name)
{
    for (Task *task : storage.tasksModel()->getAllTasks()) {
        if (task->name() == name) {
            return task;
        }
    }
    return nullptr;
}

void CompatibilityTest::testLoad_data()
{
    QTest::addColumn<QString>("fixture");
    QTest::addColumn<QStringList>("tasks");
    QTest::addColumn<int>("eventCount");

    QTest::newRow("KArm") << QStringLiteral("karm.ics")
                          << QStringList{QStringLiteral("customer BÄR/analysis=90"),
                                         QStringLiteral("customer BÄR/documenting=0"),
                                         QStringLiteral("customer BÄR/programming=183"),
                                         QStringLiteral("customer BÄR=0"),
                                         QStringLiteral("phone with mother=156")}
                          << 5;
    QTest::newRow("5.x") << QStringLiteral("ktimetracker-5.ics") << QStringList{QStringLiteral("Project/Subtask=60"), QStringLiteral("Project=15")} << 2;
    QTest::newRow("6.0") << QStringLiteral("ktimetracker-6.0.ics")
                         << QStringList{QStringLiteral("Customer/Programming, testing=80"), QStringLiteral("Customer=5"), QStringLiteral("Documenting=30")}
                         << 4;
}

void CompatibilityTest::testLoad()
{
    QFETCH(QString, fixture);
    QFETCH(QStringList, tasks);
    QFETCH(int, eventCount);

    TimeTrackerStorage storage;
    QCOMPARE(storage.load(nullptr, copyFixture(this, fixture)), QString());
    QCOMPARE(describeTasks(storage), tasks);
    QCOMPARE(storage.eventsModel()->events().size(), eventCount);
}

void CompatibilityTest::testSaveAndReload_data()
{
    testLoad_data();
}

void CompatibilityTest::testSaveAndReload()
{
    QFETCH(QString, fixture);
    QFETCH(QStringList, tasks);
    QFETCH(int, eventCount);

    const QUrl url = copyFixture(this, fixture);
    TimeTrackerStorage storage;
    QCOMPARE(storage.load(nullptr, url), QString());
    QCOMPARE(storage.save(), QString());

    TimeTrackerStorage reloaded;
    QCOMPARE(reloaded.load(nullptr, url), QString());
    QCOMPARE(describeTasks(reloaded), tasks);
    QCOMPARE(reloaded.eventsModel()->events().size(), eventCount);
}

void CompatibilityTest::testTotalWithoutEvents()
{
    TimeTrackerStorage storage;
    QCOMPARE(storage.load(nullptr, copyFixture(this, QStringLiteral("ktimetracker-4.ics"))), QString());

    const Task *task = findTask(storage, QStringLiteral("total without events"));
    QVERIFY(task);
    QEXPECT_FAIL("", "The stored total is ignored, and dropped on the next save", Continue);
    QCOMPARE(task->time(), 120);
}

void CompatibilityTest::testEventWithoutDuration()
{
    TimeTrackerStorage storage;
    QCOMPARE(storage.load(nullptr, copyFixture(this, QStringLiteral("ktimetracker-4.ics"))), QString());

    const Task *withDuration = findTask(storage, QStringLiteral("event with duration"));
    QVERIFY(withDuration);
    QCOMPARE(withDuration->time(), 45);

    const Task *withoutDuration = findTask(storage, QStringLiteral("event without duration"));
    QVERIFY(withoutDuration);
    QEXPECT_FAIL("", "The duration is not derived from the start and end of the event", Continue);
    QCOMPARE(withoutDuration->time(), 120);
}

void CompatibilityTest::testNegativeEventDoesNotStartTimer()
{
    // Subtracting time adds an event that ends when it starts. KCalendarCore
    // writes such an event without an end, which must not be mistaken for the
    // event of a timer that is still running.
    TaskView taskView;
    taskView.load(copyFixture(this, QStringLiteral("ktimetracker-6.0.ics")));

    QCOMPARE(taskView.storage()->tasksModel()->getActiveTasks().size(), 0);
}

void CompatibilityTest::testOrphanedParent()
{
    TimeTrackerStorage storage;
    QVERIFY(!storage.load(nullptr, copyFixture(this, QStringLiteral("orphaned-parent.ics"))).isEmpty());

    // The task is reported, but it is not lost.
    const QStringList expected{QStringLiteral("Orphan=20"), QStringLiteral("Regular=0")};
    QCOMPARE(describeTasks(storage), expected);
}

void CompatibilityTest::testMalformedFileIsReported()
{
    TimeTrackerStorage storage;
    const QString error = storage.load(nullptr, copyFixture(this, QStringLiteral("malformed.ics")));
    QEXPECT_FAIL("", "The result of reading the file is ignored", Continue);
    QVERIFY(!error.isEmpty());
}

void CompatibilityTest::testMalformedFileIsNotOverwritten()
{
    const QUrl url = copyFixture(this, QStringLiteral("malformed.ics"));
    const QString before = readTextFile(url.toLocalFile());
    QVERIFY(!before.isEmpty());

    TimeTrackerStorage storage;
    storage.load(nullptr, url);
    if (storage.isLoaded()) {
        storage.save();
    }

    QEXPECT_FAIL("", "The unreadable file is replaced with an empty calendar", Continue);
    QCOMPARE(readTextFile(url.toLocalFile()), before);
}

void CompatibilityTest::testForeignContentSurvives_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<bool>("survives");

    QTest::newRow("appointment") << QStringLiteral("SUMMARY:Dentist") << true;
    QTest::newRow("appointment category") << QStringLiteral("CATEGORIES:Personal") << false;
    QTest::newRow("appointment location") << QStringLiteral("LOCATION:Main Street") << false;
    QTest::newRow("journal") << QStringLiteral("SUMMARY:Diary entry") << false;
    QTest::newRow("task due date") << QStringLiteral("DUE:20200320T170000Z") << false;
    QTest::newRow("task alarm") << QStringLiteral("BEGIN:VALARM") << false;
    QTest::newRow("task custom property") << QStringLiteral("X-EXAMPLE-NOTE") << false;
}

void CompatibilityTest::testForeignContentSurvives()
{
    QFETCH(QString, text);
    QFETCH(bool, survives);

    const QUrl url = copyFixture(this, QStringLiteral("foreign-content.ics"));
    QVERIFY(readTextFile(url.toLocalFile()).contains(text));

    TimeTrackerStorage storage;
    QCOMPARE(storage.load(nullptr, url), QString());
    QCOMPARE(storage.save(), QString());

    if (!survives) {
        QEXPECT_FAIL("", "Saving writes only what KTimeTracker itself uses", Continue);
    }
    QVERIFY(readTextFile(url.toLocalFile()).contains(text));
}

QTEST_MAIN(CompatibilityTest)

#include "compatibilitytest.moc"
