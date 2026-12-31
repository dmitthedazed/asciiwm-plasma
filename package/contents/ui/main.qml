// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.plasma.plasmoid
import "scenes.js" as Scenes

WallpaperItem {
    id: root

    readonly property string scene: root.configuration.Scene in Scenes.accents ? root.configuration.Scene : "dragon"

    accentColor: Scenes.accents[scene]

    // Seen until the first frame, and if the native part cannot run.
    Rectangle {
        anchors.fill: parent
        color: "#020204"
    }
    Image {
        anchors.fill: parent
        visible: picture.status === Loader.Error || (picture.item?.failed ?? false)
        source: visible ? Qt.resolvedUrl("../images/" + root.scene + ".jpg") : ""
        fillMode: Image.PreserveAspectCrop
    }
    Loader {
        id: picture
        anchors.fill: parent
        source: "Picture.qml"
        visible: !(item?.failed ?? false)

        Binding { target: picture.item; property: "name"; value: root.scene; when: picture.item }
        Binding { target: picture.item; property: "scaling"; value: root.configuration.CharacterScale / 100; when: picture.item }
        Binding { target: picture.item; property: "rate"; value: root.configuration.FrameRate; when: picture.item }
        Binding { target: picture.item; property: "everywhere"; value: root.configuration.Everywhere; when: picture.item }
        Binding { target: picture.item; property: "span"; value: root.configuration.Span; when: picture.item }
    }
}
