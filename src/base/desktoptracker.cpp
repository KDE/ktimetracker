/*
    SPDX-FileCopyrightText: 2003 Tomas Pospisek <tpo@sourcepole.ch>
    SPDX-FileCopyrightText: 2019 Alexander Potashev <aspotashev@gmail.com>
    SPDX-FileCopyrightText: 2026 Jason C. Hammons <jason@hammons.llc>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "desktoptracker.h"

#include <QTimer>

#include <algorithm>

#include "ktimetracker.h"
#include "ktt_debug.h"

DesktopTracker::DesktopTracker(DesktopBackend *backend, QObject *parent)
    : QObject(parent)
    , m_timer(new QTimer(this))
    , m_backend(backend)
{
    if (m_backend) {
        // currentDesktop() returns -1 if the current desktop cannot be determined;
        // desktops beyond maxDesktops are not tracked
        int currentDesktop = m_backend->currentDesktop();
        if (currentDesktop < 0 || currentDesktop >= maxDesktops) {
            currentDesktop = 0;
        }
        m_previousDesktop = currentDesktop;
        m_desktop = currentDesktop;
        // Setup desktop change handling
        connect(m_backend, &DesktopBackend::desktopChanged, this, &DesktopTracker::handleDesktopChange);
    }
    m_timer->setSingleShot(true);
    connect(m_timer, &QTimer::timeout, this, &DesktopTracker::changeTimers);
}

void DesktopTracker::handleDesktopChange(int desktop)
{
    // Do not track desktops beyond the supported range: stop the tasks of the
    // desktop we are leaving, but do not start new ones
    if (desktop >= maxDesktops) {
        for (Task *task : m_desktopTracker[m_previousDesktop]) {
            Q_EMIT leftActiveDesktop(task);
        }
        m_timer->stop();
        return;
    }
    m_desktop = desktop;

    // If user changes back and forth between desktops rapidly and frequently,
    // the data file can get huge fast if logging is turned on. Then saving
    // gets slower, etc. There's no benefit in saving a lot of start/stop
    // events that are very small. Wait a bit to make sure the user is settled.
    m_timer->start(KTimeTrackerSettings::minActiveTime() * 1000);
}

void DesktopTracker::changeTimers()
{
    // m_desktop is a 0-based position
    // notify start all tasks setup for running on desktop

    // stop trackers for m_previousDesktop
    for (Task *task : m_desktopTracker[m_previousDesktop]) {
        Q_EMIT leftActiveDesktop(task);
    }

    // start trackers for desktop
    for (Task *task : m_desktopTracker[m_desktop]) {
        Q_EMIT reachedActiveDesktop(task);
    }

    m_previousDesktop = m_desktop;
}

QString DesktopTracker::startTracking()
{
    if (m_backend) {
        int currentDesktop = m_backend->currentDesktop();
        if (currentDesktop < 0) {
            currentDesktop = 0;
        }

        if (currentDesktop >= maxDesktops) {
            return QStringLiteral("desktop number too high, desktop tracking will not work");
        }

        for (Task *task : m_desktopTracker[currentDesktop]) {
            Q_EMIT reachedActiveDesktop(task);
        }
    }
    return QString();
}

void DesktopTracker::registerForDesktops(Task *task, DesktopList desktopList)
{
    qCDebug(KTT_LOG) << "Entering function";
    // if no desktop is marked, disable auto tracking for this task
    if (desktopList.empty()) {
        for (int i = 0; i < maxDesktops; ++i) {
            TaskVector *v = &(m_desktopTracker[i]);
            TaskVector::iterator tit = std::find(v->begin(), v->end(), task);
            if (tit != v->end()) {
                m_desktopTracker[i].erase(tit);
            }
            // if the task was previously tracking this desktop then
            // emit a signal that is not tracking it any more
            if (m_backend && i == m_backend->currentDesktop()) {
                Q_EMIT leftActiveDesktop(task);
            }
        }
        qCDebug(KTT_LOG) << "Leaving function, desktopList.size=0";
        return;
    }

    // If desktop contains entries then configure desktopTracker
    // If a desktop was disabled, it will not be stopped automatically.
    // If enabled: Start it now.
    if (!desktopList.empty()) {
        for (int i = 0; i < maxDesktops; ++i) {
            TaskVector &v = m_desktopTracker[i];
            TaskVector::iterator tit = std::find(v.begin(), v.end(), task);
            // Is desktop i in the desktop list?
            if (std::find(desktopList.begin(), desktopList.end(), i) != desktopList.end()) {
                if (tit == v.end()) {
                    // not yet in start vector
                    v.push_back(task); // track in desk i
                }
            } else {
                // delete it
                if (tit != v.end()) {
                    // not in start vector any more
                    v.erase(tit); // so we delete it from desktopTracker
                    // if the task was previously tracking this desktop then
                    // emit a signal that is not tracking it any more
                    if (m_backend && i == m_backend->currentDesktop()) {
                        Q_EMIT leftActiveDesktop(task);
                    }
                }
            }
        }
        startTracking();
    }
    qCDebug(KTT_LOG) << "Leaving function";
}

#include "moc_desktoptracker.cpp"
