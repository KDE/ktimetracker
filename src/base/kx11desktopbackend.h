/*
    SPDX-FileCopyrightText: 2026 Jason C. Hammons <jason@hammons.llc>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#ifndef KTIMETRACKER_KX11DESKTOPBACKEND_H
#define KTIMETRACKER_KX11DESKTOPBACKEND_H

#include "desktopbackend.h"

/*!
 * DesktopBackend implementation for the X11 platform, based on KX11Extras.
 *
 * It reads the _NET_CURRENT_DESKTOP and related root window properties,
 * which makes it work with any compliant X11 window manager.
 */
class KX11DesktopBackend : public DesktopBackend
{
    Q_OBJECT

public:
    explicit KX11DesktopBackend(QObject *parent = nullptr);

    bool isReady() const override;
    int desktopCount() const override;
    int currentDesktop() const override;
    QString desktopName(int position) const override;

private Q_SLOTS:
    /*!
     * \a desktop is the 1-based desktop number, as reported by KX11Extras.
     */
    void handleDesktopChanged(int desktop);
};

#endif // KTIMETRACKER_KX11DESKTOPBACKEND_H
