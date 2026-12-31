/*
    SPDX-FileCopyrightText: 2026 Jason C. Hammons <jason@hammons.llc>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef KTIMETRACKER_DESKTOPBACKEND_H
#define KTIMETRACKER_DESKTOPBACKEND_H

#include <QObject>
#include <QString>

/*!
 * DesktopBackend provides access to the windowing system's virtual desktops.
 *
 * The auto tracking feature (tasks associated with virtual desktops) is built
 * on this interface. Desktops are addressed by 0-based position: the first
 * desktop is at position 0.
 */
class DesktopBackend : public QObject
{
    Q_OBJECT

public:
    explicit DesktopBackend(QObject *parent = nullptr)
        : QObject(parent)
    {
    }
    ~DesktopBackend() override = default;

    /*!
     * Creates a backend suitable for the current platform.
     *
     * Returns the backend, or nullptr if virtual desktops are not available.
     */
    static DesktopBackend *createDesktopBackend(QObject *parent = nullptr);

    /*!
     * Returns whether the current desktop can be queried.
     */
    virtual bool isReady() const = 0;

    /*!
     * Returns the number of virtual desktops.
     */
    virtual int desktopCount() const = 0;

    /*!
     * Returns the 0-based position of the currently active desktop, or -1
     * if it cannot be determined.
     */
    virtual int currentDesktop() const = 0;

    /*!
     * Returns the name of the desktop at the given 0-based position, or an
     * empty string if it cannot be determined.
     */
    virtual QString desktopName(int position) const = 0;

Q_SIGNALS:
    /*!
     * Emitted when the active desktop changes.
     *
     * \a position is the 0-based position of the newly active desktop.
     */
    void desktopChanged(int position);
};

#endif // KTIMETRACKER_DESKTOPBACKEND_H
