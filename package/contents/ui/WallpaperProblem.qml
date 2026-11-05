/*
    SPDX-FileCopyrightText: 2026 Daniel Ramos <Capitain_Jack@yahoo.com>

    SPDX-License-Identifier: GPL-2.0-or-later
*/

import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

/**
 * The wallpaper says why it cannot show the selected picture, and offers the default wallpaper as a choice.
 * Nothing is replaced until the button is pressed (ORDER 346f-5, audit 343 U32).
 */
Rectangle {
    id: root

    property alias text: message.text
    property alias explanation: message.explanation
    property alias actionText: useDefault.text
    signal useDefaultRequested()

    color: Qt.rgba(Kirigami.Theme.backgroundColor.r, Kirigami.Theme.backgroundColor.g, Kirigami.Theme.backgroundColor.b, 0.85)

    Kirigami.PlaceholderMessage {
        id: message
        anchors.centerIn: parent
        width: Math.min(parent.width - Kirigami.Units.gridUnit * 4, Kirigami.Units.gridUnit * 30)
        icon.name: "dialog-warning"

        helpfulAction: Kirigami.Action {
            id: useDefault
            icon.name: "preferences-desktop-wallpaper"
            onTriggered: root.useDefaultRequested()
        }
    }
}
