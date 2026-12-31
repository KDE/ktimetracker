# SPDX-FileCopyrightText: 2024 Thiago Masato Costa Sueto <thiago.sueto@kde.org>
# SPDX-FileCopyrightText: 2026 Jason C. Hammons <jason@hammons.llc>
# SPDX-License-Identifier: BSD-2-Clause

target_sources(ktt-general
    PRIVATE
    desktopbackend.h
    desktoplist.h
    reportcriteria.h
)

target_link_libraries(ktt-general
    PRIVATE
    ktt-deps
)

target_sources(ktt-base
    PRIVATE
    ${ktt-dbus}
    desktopbackend.cpp
    desktoptracker.cpp desktoptracker.h
    kx11desktopbackend.cpp kx11desktopbackend.h
    focusdetector.cpp focusdetector.h
    idletimedetector.cpp idletimedetector.h
    ktimetrackerutility.cpp ktimetrackerutility.h
    mainwindow.cpp mainwindow.h
    taskview.cpp taskview.h
    timetrackerstorage.cpp timetrackerstorage.h
    timetrackerwidget.cpp timetrackerwidget.h
    tray.cpp tray.h
    treeviewheadercontextmenu.cpp treeviewheadercontextmenu.h
)

target_link_libraries(ktt-base
    PRIVATE
    ktt-deps
    ktt-widgets
    ktt-settings
    ktt-dialogs
    ktt-file
)
