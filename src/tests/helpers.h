/*
    SPDX-FileCopyrightText: 2019 Alexander Potashev <aspotashev@gmail.com>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#ifndef KTIMETRACKER_HELPERS_H
#define KTIMETRACKER_HELPERS_H

#include <QObject>
#include <QString>

class TaskView;

/*!
 * Keeps a test away from the desktop and the settings of the user running it.
 *
 * Uses a temporary home directory, no session bus and, on Linux and FreeBSD,
 * the offscreen platform unless QT_QPA_PLATFORM is set.
 *
 * Call it from a static initMain() function of the test class. In
 * initTestCase() it is too late: Qt has already connected to the desktop.
 */
void isolateTestEnvironment();

/*!
 * Copies the file \a name from src/tests/data, so that a test can write to it.
 *
 * Returns the location of the copy, or an empty URL on failure. The copy is
 * removed when \a parent is destroyed.
 */
QUrl copyFixture(QObject *parent, const QString &name);

QUrl createTempFile(QObject *parent);
TaskView *createTaskView(QObject *parent, bool simpleTree);
QString readTextFile(const QString &path);

#endif // KTIMETRACKER_HELPERS_H
