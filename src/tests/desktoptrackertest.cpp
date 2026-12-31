/*
    SPDX-FileCopyrightText: 2026 Jason C. Hammons <jason@hammons.llc>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include <QSignalSpy>
#include <QTest>

#include "base/desktopbackend.h"
#include "base/desktoptracker.h"
#include "base/taskview.h"
#include "ktimetracker.h"
#include "model/task.h"

#include "helpers.h"

/*!
 * A DesktopBackend that the tests control.
 *
 * Desktops are 0-based, as with all DesktopBackend implementations.
 */
class FakeDesktopBackend : public DesktopBackend
{
    Q_OBJECT

public:
    explicit FakeDesktopBackend(int desktopCount = 4, QObject *parent = nullptr)
        : DesktopBackend(parent)
        , m_desktopCount(desktopCount)
        , m_current(0)
    {
    }

    bool isReady() const override
    {
        return m_desktopCount > 0;
    }
    int desktopCount() const override
    {
        return m_desktopCount;
    }
    int currentDesktop() const override
    {
        return m_current;
    }
    QString desktopName(int position) const override
    {
        return QStringLiteral("Desktop %1").arg(position + 1);
    }

    void setCurrentDesktop(int position)
    {
        m_current = position;
        Q_EMIT desktopChanged(position);
    }

private:
    int m_desktopCount;
    int m_current;
};

class DesktopTrackerTest : public QObject
{
    Q_OBJECT

public:
    static void initMain()
    {
        isolateTestEnvironment();
    }

private Q_SLOTS:
    void initTestCase();
    void testNullBackend();
    void testRegistrationOnCurrentDesktop();
    void testDesktopSwitch();
    void testRapidSwitchIsDebounced();
    void testUnregisterOnCurrentDesktop();
    void testStartTrackingErrorForTooManyDesktops();
    void testSwitchToTooManyDesktopsStopsTasks();
};

void DesktopTrackerTest::initTestCase()
{
    // Register Task* so that QSignalSpy can capture the signal arguments.
    qRegisterMetaType<Task *>();

    // Process desktop changes without the usual debounce delay, so that the
    // tests do not have to wait for the configured minimum active time.
    KTimeTrackerSettings::setMinActiveTime(0);
}

static Task *createTaskOnDesktop(TaskView *taskView, const QString &name, int desktop)
{
    DesktopList desktops;
    desktops.append(desktop);
    return taskView->addTask(name, QString(), 0, 0, desktops, nullptr);
}

static void spinEventLoop()
{
    // Let the zero-timeout debounce timer fire.
    QTest::qWait(100);
}

void DesktopTrackerTest::testSwitchToTooManyDesktopsStopsTasks()
{
    FakeDesktopBackend backend(4, this);
    DesktopTracker tracker(&backend, this);

    auto *taskView = createTaskView(this, false);
    auto *task = createTaskOnDesktop(taskView, QStringLiteral("task"), 0);

    QSignalSpy reachedSpy(&tracker, &DesktopTracker::reachedActiveDesktop);
    QSignalSpy leftSpy(&tracker, &DesktopTracker::leftActiveDesktop);

    // Registering a task on the currently active desktop starts it right away.
    tracker.registerForDesktops(task, DesktopList() << 0);
    QCOMPARE(reachedSpy.count(), 1);

    // Switching beyond the supported range stops the running tasks without
    // starting new ones.
    backend.setCurrentDesktop(maxDesktops + 5);
    QCOMPARE(leftSpy.count(), 1);
    QCOMPARE(leftSpy.first().first().value<Task *>(), task);
    QCOMPARE(reachedSpy.count(), 1);

    // Switching back to a valid desktop starts the task again.
    backend.setCurrentDesktop(0);
    spinEventLoop();
    QCOMPARE(reachedSpy.count(), 2);
    QCOMPARE(reachedSpy.last().first().value<Task *>(), task);
}

void DesktopTrackerTest::testNullBackend()
{
    auto *taskView = createTaskView(this, false);
    auto *task = createTaskOnDesktop(taskView, QStringLiteral("task"), 0);

    DesktopTracker tracker(nullptr);
    QCOMPARE(tracker.desktopCount(), 0);

    // A null backend simply means desktop tracking is unavailable.
    QSignalSpy reachedSpy(&tracker, &DesktopTracker::reachedActiveDesktop);
    QSignalSpy leftSpy(&tracker, &DesktopTracker::leftActiveDesktop);

    QVERIFY(tracker.startTracking().isEmpty());
    tracker.registerForDesktops(task, DesktopList() << 0);
    QVERIFY(tracker.startTracking().isEmpty());

    QCOMPARE(reachedSpy.count(), 0);
    QCOMPARE(leftSpy.count(), 0);
}

void DesktopTrackerTest::testRegistrationOnCurrentDesktop()
{
    FakeDesktopBackend backend(4, this); // current desktop is 0
    DesktopTracker tracker(&backend, this);
    QCOMPARE(tracker.desktopCount(), 4);

    auto *taskView = createTaskView(this, false);
    auto *task = createTaskOnDesktop(taskView, QStringLiteral("task"), 0);

    QSignalSpy reachedSpy(&tracker, &DesktopTracker::reachedActiveDesktop);

    // Registering a task on the currently active desktop starts it right away.
    tracker.registerForDesktops(task, DesktopList() << 0);

    QCOMPARE(reachedSpy.count(), 1);
    QCOMPARE(reachedSpy.first().first().value<Task *>(), task);
}

void DesktopTrackerTest::testDesktopSwitch()
{
    FakeDesktopBackend backend(4, this); // current desktop is 0
    DesktopTracker tracker(&backend, this);

    auto *taskView = createTaskView(this, false);
    auto *taskA = createTaskOnDesktop(taskView, QStringLiteral("task A"), 1);
    auto *taskB = createTaskOnDesktop(taskView, QStringLiteral("task B"), 2);

    tracker.registerForDesktops(taskA, DesktopList() << 1);
    tracker.registerForDesktops(taskB, DesktopList() << 2);

    QSignalSpy reachedSpy(&tracker, &DesktopTracker::reachedActiveDesktop);
    QSignalSpy leftSpy(&tracker, &DesktopTracker::leftActiveDesktop);
    QCOMPARE(reachedSpy.count(), 0);
    QCOMPARE(leftSpy.count(), 0);

    // Switch to desktop 1: task A starts, task B does not.
    backend.setCurrentDesktop(1);
    spinEventLoop();
    QCOMPARE(reachedSpy.count(), 1);
    QCOMPARE(reachedSpy.first().first().value<Task *>(), taskA);
    QCOMPARE(leftSpy.count(), 0);

    // Switch to desktop 2: task A stops, task B starts.
    backend.setCurrentDesktop(2);
    spinEventLoop();
    QCOMPARE(reachedSpy.count(), 2);
    QCOMPARE(reachedSpy.last().first().value<Task *>(), taskB);
    QCOMPARE(leftSpy.count(), 1);
    QCOMPARE(leftSpy.first().first().value<Task *>(), taskA);
}

void DesktopTrackerTest::testRapidSwitchIsDebounced()
{
    FakeDesktopBackend backend(4, this); // current desktop is 0
    DesktopTracker tracker(&backend, this);

    auto *taskView = createTaskView(this, false);
    auto *taskA = createTaskOnDesktop(taskView, QStringLiteral("task A"), 1);
    auto *taskB = createTaskOnDesktop(taskView, QStringLiteral("task B"), 2);
    auto *taskC = createTaskOnDesktop(taskView, QStringLiteral("task C"), 3);

    tracker.registerForDesktops(taskA, DesktopList() << 1);
    tracker.registerForDesktops(taskB, DesktopList() << 2);
    tracker.registerForDesktops(taskC, DesktopList() << 3);

    QSignalSpy reachedSpy(&tracker, &DesktopTracker::reachedActiveDesktop);
    QSignalSpy leftSpy(&tracker, &DesktopTracker::leftActiveDesktop);

    // Rapidly pass through desktops 1 and 2 without settling. The debounce
    // timer restarts on every change, so only the final desktop (3) is
    // reached; tasks on the intermediate desktops are never started.
    backend.setCurrentDesktop(1);
    backend.setCurrentDesktop(2);
    backend.setCurrentDesktop(3);
    spinEventLoop();

    QCOMPARE(reachedSpy.count(), 1);
    QCOMPARE(reachedSpy.first().first().value<Task *>(), taskC);
    QCOMPARE(leftSpy.count(), 0);
}

void DesktopTrackerTest::testUnregisterOnCurrentDesktop()
{
    FakeDesktopBackend backend(4, this); // current desktop is 0
    DesktopTracker tracker(&backend, this);

    auto *taskView = createTaskView(this, false);
    auto *task = createTaskOnDesktop(taskView, QStringLiteral("task"), 0);

    QSignalSpy reachedSpy(&tracker, &DesktopTracker::reachedActiveDesktop);
    QSignalSpy leftSpy(&tracker, &DesktopTracker::leftActiveDesktop);

    // The task is registered on the current desktop, so it starts immediately.
    tracker.registerForDesktops(task, DesktopList() << 0);
    QCOMPARE(reachedSpy.count(), 1);

    // Deregistering it from the current desktop stops it immediately.
    tracker.registerForDesktops(task, DesktopList());
    QCOMPARE(leftSpy.count(), 1);
    QCOMPARE(leftSpy.first().first().value<Task *>(), task);
}

void DesktopTrackerTest::testStartTrackingErrorForTooManyDesktops()
{
    // KTimeTracker tracks at most maxDesktops desktops. A backend reporting a
    // current desktop beyond that range must not be tracked and must yield an
    // error from startTracking().
    FakeDesktopBackend backend(maxDesktops + 5, this);
    DesktopTracker tracker(&backend, this);

    QCOMPARE(tracker.desktopCount(), maxDesktops + 5);

    backend.setCurrentDesktop(maxDesktops);
    QVERIFY(!tracker.startTracking().isEmpty());

    // Desktops beyond the supported range are not tracked.
    auto *taskView = createTaskView(this, false);
    auto *task = createTaskOnDesktop(taskView, QStringLiteral("task"), maxDesktops);
    QSignalSpy reachedSpy(&tracker, &DesktopTracker::reachedActiveDesktop);
    tracker.registerForDesktops(task, DesktopList() << (maxDesktops - 1));
    QCOMPARE(reachedSpy.count(), 0);
}

QTEST_MAIN(DesktopTrackerTest)

#include "desktoptrackertest.moc"
