import bb.cascades 1.4
Container {
    id: target
    property string iconName
    property int glyphSize: 66
    signal tapped()
    preferredWidth: 110
    preferredHeight: 108
    verticalAlignment: VerticalAlignment.Center
    layout: DockLayout {}
    background: Color.create("#01000000")
    gestureHandlers: [ TapHandler { onTapped: target.tapped() } ]
    ImageView {
        imageSource: "asset:///passport/icons/" + target.iconName + ".png"
        preferredWidth: target.glyphSize
        preferredHeight: target.glyphSize
        horizontalAlignment: HorizontalAlignment.Center
        verticalAlignment: VerticalAlignment.Center
    }
}
