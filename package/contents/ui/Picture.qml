// SPDX-License-Identifier: GPL-3.0-or-later
import QtQuick
import "native"

Item {
    id: root

    property alias name: scene.name
    property alias scaling: scene.scaling
    property alias rate: scene.rate
    property alias everywhere: scene.everywhere
    property alias span: scene.span
    readonly property alias failed: scene.failed

    Scene {
        id: scene
        anchors.fill: parent
        renderer: Qt.resolvedUrl("native/asciiwm-renderer")
    }
    Glyphs {
        id: font
        width: 1
        height: 1
        cell: scene.cell
    }
    ShaderEffect {
        readonly property bool eye: scene.name === "eye"
        property var cells: scene
        property var glyphs: font
        property size pixels: scene.pixels
        property point origin: scene.origin
        property size pitch: scene.pitch
        property size cell: Qt.size(scene.cell.width, scene.cell.height)
        property size grid: Qt.size(scene.grid.width, scene.grid.height)
        property real ambient: eye ? 0 : 44 / 255
        property color ground: eye ? "#030205" : "#020204"

        anchors.fill: parent
        visible: scene.grid.width > 0
        blending: false
        fragmentShader: "native/cells.frag.qsb"
    }
}
