/*
    SPDX-FileCopyrightText: 2019 Alexander Potashev <aspotashev@gmail.com>
    SPDX-FileCopyrightText: 2026 Jason C. Hammons <jason@hammons.llc>

    SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-only OR LicenseRef-KDE-Accepted-GPL
*/

#include "taskpropertiesdialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>

#include <KLocalizedString>
#include <KPluralHandlingSpinBox>

#include "base/desktopbackend.h"

TaskPropertiesDialog::TaskPropertiesDialog(QWidget *parent,
                                           const QString &caption,
                                           const QString &name,
                                           const QString &description,
                                           const DesktopList &desktops,
                                           DesktopBackend *backend)
    : QDialog(parent)
    , m_backend(backend)
    , m_nameText(nullptr)
    , m_descText(nullptr)
{
    setWindowTitle(caption);
    setModal(true);
    setMinimumSize(500, 330);

    auto *mainLayout = new QVBoxLayout(this);
    setLayout(mainLayout);

    // Task group
    auto *infoGroup = new QGroupBox(i18nc("@title:group", "Task"), this);
    auto *infoLayout = new QGridLayout(infoGroup);
    infoGroup->setLayout(infoLayout);

    m_nameText = new QLineEdit(name, infoGroup);
    m_nameText->setWhatsThis(i18nc("@info:whatsthis",
                                   "<p>Enter the name of the task here. You can choose it freely.</p>\n"
                                   "<p><i>Example:</i> phone with mother</p>"));
    infoLayout->addWidget(m_nameText, 0, 1);
    infoLayout->addWidget(new QLabel(i18n("Task Name:")), 0, 0);

    m_descText = new QPlainTextEdit(description, infoGroup);
    m_descText->setWordWrapMode(QTextOption::WordWrap);
    infoLayout->addWidget(m_descText, 1, 1);
    infoLayout->addWidget(new QLabel(i18n("Task Description:")), 1, 0);

    // Desktop tracking group
    m_trackingGroup = new QGroupBox(i18nc("@title:group", "Auto Tracking"), this);
    m_trackingGroup->setCheckable(true);
    m_trackingGroup->hide();
    m_trackingGroup->setChecked(!desktops.isEmpty());
    auto *trackingLayout = new QHBoxLayout(m_trackingGroup);
    m_trackingGroup->setLayout(trackingLayout);
    m_scrollArea = new QScrollArea(m_trackingGroup);

    auto *desktopsWidget = new QWidget(m_trackingGroup);
    auto *desktopsLayout = new QGridLayout(m_scrollArea);

    // Do not show the tracking group when virtual desktops are not available,
    // e.g. on Windows or on Wayland without KWin
    const bool desktopsAvailable = m_backend && m_backend->isReady() && m_backend->desktopCount() > 0;
    if (desktopsAvailable) {
        const int numDesktops = m_backend->desktopCount();
        desktopsLayout->addItem(new QSpacerItem(50, 0), 0, 2, numDesktops, 1);
        desktopsWidget->setLayout(desktopsLayout);

        for (int i = 0; i < numDesktops; ++i) {
            desktopsLayout->addWidget(new QLabel(i18nc("order number of desktop: 1, 2, ...", "%1.", i + 1)), i, 0);

            auto *checkbox = new QCheckBox(m_backend->desktopName(i));
            desktopsLayout->addWidget(checkbox, i, 1);
            m_trackingDesktops.append(checkbox);
        }

        for (int index : desktops) {
            if (index >= 0 && index < numDesktops) {
                m_trackingDesktops[index]->setChecked(true);
            }
        }

        trackingLayout->addStretch(1);
        trackingLayout->addWidget(m_scrollArea);
        trackingLayout->addStretch(1);
        m_trackingGroup->show();
    }
    m_scrollArea->setWidget(desktopsWidget);
    m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    auto *m_buttonBox = new QDialogButtonBox(this);
    m_buttonBox->setStandardButtons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);

    connect(m_buttonBox, &QDialogButtonBox::accepted, this, &TaskPropertiesDialog::accept);
    connect(m_buttonBox, &QDialogButtonBox::rejected, this, &TaskPropertiesDialog::reject);

    mainLayout->addWidget(infoGroup);
    if (desktopsAvailable) {
        mainLayout->addWidget(m_trackingGroup, 0);
        mainLayout->addStretch(0);
    }
    mainLayout->addWidget(m_buttonBox);
}

QString TaskPropertiesDialog::name() const
{
    return m_nameText->text();
}

QString TaskPropertiesDialog::description() const
{
    return m_descText->toPlainText();
}

DesktopList TaskPropertiesDialog::desktops() const
{
    DesktopList res;
    if (m_trackingGroup->isChecked()) {
        int i = 0;
        for (auto *checkbox : m_trackingDesktops) {
            if (checkbox->isChecked()) {
                res.append(i);
            }

            i++;
        }
    }

    return res;
}
