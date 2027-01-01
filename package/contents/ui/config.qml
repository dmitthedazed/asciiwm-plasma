// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import QtQuick.Controls as QQC2
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.kcmutils as KCM
import "scenes.js" as Scenes

ColumnLayout {
    id: root

    property string cfg_Scene
    property int cfg_CharacterScale
    property int cfg_FrameRate
    property int cfg_AutoCycle
    property alias cfg_Everywhere: everywhere.checked
    property alias cfg_Span: span.checked
    property alias formLayout: form

    onCfg_SceneChanged: Qt.callLater(grid.mark)

    spacing: Kirigami.Units.smallSpacing

    function tr(text) {
        return i18nd("plasma_wallpaper_io.github.dmitthedazed.asciiwm", text);
    }

    Kirigami.FormLayout {
        id: form
        Layout.fillWidth: true
        twinFormLayouts: parentLayout

        QQC2.ComboBox {
            id: group
            Kirigami.FormData.label: root.tr("Scenes:")
            model: [root.tr("All")].concat(Scenes.groups.map(g => root.tr(g.title)))
        }
        QQC2.SpinBox {
            Kirigami.FormData.label: root.tr("Character size:")
            from: 75
            to: 400
            stepSize: 25
            value: root.cfg_CharacterScale
            onValueModified: root.cfg_CharacterScale = value
            textFromValue: value => value + " %"
            valueFromText: text => parseInt(text)
        }
        QQC2.SpinBox {
            Kirigami.FormData.label: root.tr("Frames per second, at most:")
            from: 10
            to: 60
            stepSize: 5
            value: root.cfg_FrameRate
            onValueModified: root.cfg_FrameRate = value
        }
        QQC2.SpinBox {
            Kirigami.FormData.label: root.tr("Auto-advance to the next scene every (seconds, 0 disables):")
            from: 0
            to: 3600
            stepSize: 5
            value: root.cfg_AutoCycle
            onValueModified: root.cfg_AutoCycle = value
        }
        QQC2.CheckBox {
            id: span
            Kirigami.FormData.label: root.tr("Several screens:")
            text: root.tr("Continue one scene across screens with the same settings")
        }
        QQC2.CheckBox {
            id: everywhere
            Kirigami.FormData.label: root.tr("Mouse:")
            text: root.tr("Follow it over windows too, and pause when they hide the scene")
        }
    }

    KCM.GridView {
        id: grid
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.minimumHeight: Kirigami.Units.gridUnit * 14
        Layout.preferredHeight: Kirigami.Units.gridUnit * 14
        framedView: false

        view.implicitCellWidth: Kirigami.Units.gridUnit * 10
        view.implicitCellHeight: Kirigami.Units.gridUnit * 7
        view.model: group.currentIndex > 0 ? Scenes.groups[group.currentIndex - 1].scenes : Object.keys(Scenes.accents)
        // A new model and the arrow keys both change currentIndex, so a binding would not last.
        function mark() {
            view.currentIndex = view.model.indexOf(root.cfg_Scene);
        }
        view.onModelChanged: Qt.callLater(mark)
        view.delegate: KCM.GridDelegate {
            id: tile
            required property string modelData
            required property int index

            text: modelData.charAt(0).toUpperCase() + modelData.slice(1)
            hoverEnabled: true
            thumbnailAvailable: true
            thumbnail: Image {
                anchors.fill: parent
                source: Qt.resolvedUrl("../images/" + tile.modelData + ".jpg")
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
            }
            onClicked: root.cfg_Scene = modelData
        }
    }
}
