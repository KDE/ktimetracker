/*
    SPDX-FileCopyrightText: 2019 Alexander Potashev <aspotashev@gmail.com>
    SPDX-FileCopyrightText: 2026 Jason C. Hammons <jason@hammons.llc>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#ifndef KTIMETRACKER_TASKPROPERTIESDIALOG_H
#define KTIMETRACKER_TASKPROPERTIESDIALOG_H

#include <QDialog>
#include <QList>
#include <QScrollArea>

#include "base/desktoplist.h"

class DesktopBackend;
class QLineEdit;
class QPlainTextEdit;
class QGroupBox;
class QCheckBox;

class TaskPropertiesDialog : public QDialog
{
public:
    TaskPropertiesDialog(QWidget *parent,
                         const QString &caption,
                         const QString &name,
                         const QString &description,
                         const DesktopList &desktops,
                         DesktopBackend *backend = nullptr);
    ~TaskPropertiesDialog() override = default;

    QString name() const;
    QString description() const;
    DesktopList desktops() const;

private:
    QScrollArea *m_scrollArea;
    DesktopBackend *m_backend = nullptr; // not owned
    QLineEdit *m_nameText;
    QPlainTextEdit *m_descText;
    QGroupBox *m_trackingGroup;
    QList<QCheckBox *> m_trackingDesktops;
};

#endif // KTIMETRACKER_TASKPROPERTIESDIALOG_H
