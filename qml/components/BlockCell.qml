import QtQuick

// Sprite delegate backed by BlockImageProvider (atlased by the scene graph).
// Empty cells keep visible: true with source: "" so Grid preserves cell geometry
// without creating scene-graph paint nodes for empty slots.
Image {
    id: root

    property int pieceType: 0
    property bool isGhost: false
    property bool isClearing: false

    asynchronous: false
    cache: true
    smooth: false
    mipmap: false
    sourceSize: Qt.size(Math.max(1, Math.round(width * 2)), Math.max(1, Math.round(height * 2)))
    source: pieceType <= 0 ? ""
          : isClearing     ? "image://blocks/clear"
          : isGhost        ? ("image://blocks/" + pieceType + "/ghost")
          :                  ("image://blocks/" + pieceType + "/solid")
}
