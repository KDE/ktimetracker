/*
    SPDX-FileCopyrightText: 2026 Jason C. Hammons <jason@hammons.llc>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

#include "desktopbackend.h"

#include "kx11desktopbackend.h"

#ifdef Q_OS_LINUX
#include <KWindowSystem>
#endif

DesktopBackend *DesktopBackend::createDesktopBackend(QObject *parent)
{
#ifdef Q_OS_LINUX
    if (KWindowSystem::isPlatformX11()) {
        return new KX11DesktopBackend(parent);
    }
#endif
    return nullptr;
}
