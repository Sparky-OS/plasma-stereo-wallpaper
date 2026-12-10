import QtQuick
// Test stand-in for the real component: a picture whose name contains "broken" fails to load, an empty one has no source.
Item {
    property var source
    property int fillMode
    property size sourceSize
    property color color
    property bool blur
    property bool forceImageAnimation
    property bool enable3D: true
    readonly property int status: String(source) === "" ? Image.Null : (String(source).indexOf("broken") >= 0 ? Image.Error : Image.Ready)
}
