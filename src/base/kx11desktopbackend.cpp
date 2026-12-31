/*
    SPDX-FileCopyrightText: 2026 Jason C. Hammons <jason@hammons.llc>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "kx11desktopbackend.h"

#ifdef Q_OS_LINUX
#include <KWindowSystem>
#include <KX11Extras>
#endif

#include <algorithm>

KX11DesktopBackend::KX11DesktopBackend(QObject *parent)
    : DesktopBackend(parent)
{
#ifdef Q_OS_LINUX
    if (KWindowSystem::isPlatformX11()) {
        connect(KX11Extras::self(), &KX11Extras::currentDesktopChanged, this, &KX11DesktopBackend::handleDesktopChanged);
    }
#endif
}

bool KX11DesktopBackend::isReady() const
{
#ifdef Q_OS_LINUX
    return KWindowSystem::isPlatformX11();
#else
    return false;
#endif
}

int KX11DesktopBackend::desktopCount() const
{
#ifdef Q_OS_LINUX
    if (KWindowSystem::isPlatformX11()) {
        return KX11Extras::numberOfDesktops();
    }
#endif
    return 0;
}

int KX11DesktopBackend::currentDesktop() const
{
#ifdef Q_OS_LINUX
    if (KWindowSystem::isPlatformX11()) {
        // currentDesktop() is 1-based; it returns 0 if no window manager is started
        return std::max(KX11Extras::currentDesktop() - 1, 0);
    }
#endif
    return -1;
}

QString KX11DesktopBackend::desktopName(int position) const
{
#ifdef Q_OS_LINUX
    if (KWindowSystem::isPlatformX11()) {
        return KX11Extras::desktopName(position + 1);
    }
#endif
    return QString();
}

void KX11DesktopBackend::handleDesktopChanged(int desktop)
{
    // KX11Extras reports desktops with a 1-based number
    Q_EMIT desktopChanged(std::max(desktop - 1, 0));
}

#include "moc_kx11desktopbackend.cpp"
