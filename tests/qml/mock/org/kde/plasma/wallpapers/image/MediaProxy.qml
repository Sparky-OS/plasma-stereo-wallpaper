import QtQuick
import "."
// Test stand-in for plasma-workspace's MediaProxy: the provider type follows the source ("mystery:" is unknown to it).
QtObject {
    property var source: ""
    property size targetSize
    property size actualSize
    property var colorScheme
    property color customColor: "transparent"
    readonly property var modelImage: source
    readonly property int backgroundType: BackgroundType.Image
    readonly property int providerType: String(source).indexOf("mystery:") === 0 ? Provider.Unknown : Provider.Image
    property int defaultsCalls: 0
    signal sourceFileUpdated()
    function useSingleImageDefaults() { defaultsCalls++; source = "file:///default.png"; }
    function openModelImage() {}
}
