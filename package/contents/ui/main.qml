// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import org.kde.plasma.core as PlasmaCore
import org.kde.plasma.plasmoid
import "scenes.js" as Scenes

WallpaperItem {
    id: root

    readonly property string scene: root.configuration.Scene in Scenes.accents ? root.configuration.Scene : "dragon"
    readonly property var sceneList: Object.keys(Scenes.accents)

    function advanceScene() {
        var i = sceneList.indexOf(scene);
        if (i < 0) i = 0;
        var next = (i + 1) % sceneList.length;
        root.configuration.Scene = sceneList[next];
        if (autoCycleTimer.running) autoCycleTimer.restart();
    }

    accentColor: Scenes.accents[scene]

    contextualActions: [
        PlasmaCore.Action {
            text: i18nd("plasma_wallpaper_io.github.dmitthedazed.asciiwm", "Next scene")
            icon.name: "arrow-right"
            onTriggered: root.advanceScene()
        }
    ]

    Timer {
        id: autoCycleTimer
        interval: Math.max(1, root.configuration.AutoCycle || 0) * 1000
        repeat: true
        running: (root.configuration.AutoCycle || 0) > 0
        onTriggered: root.advanceScene()
    }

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
