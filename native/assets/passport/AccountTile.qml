import bb.cascades 1.4
Container {
    id: tile
    property string iconName
    property string caption
    property int feedIndex
    preferredHeight: 290
    layoutProperties: StackLayoutProperties { spaceQuota: 1 }
    background: Color.create("#202229")
    layout: DockLayout {}
    gestureHandlers: [ TapHandler { onTapped: bili.accountFeed(tile.feedIndex) } ]
    Container {
        horizontalAlignment: HorizontalAlignment.Center
        verticalAlignment: VerticalAlignment.Center
        ImageView {
            imageSource: "asset:///passport/icons/" + tile.iconName + ".png"
            preferredHeight: 104
            preferredWidth: 104
            horizontalAlignment: HorizontalAlignment.Center
        }
        Label {
            text: tile.caption
            textStyle.fontSize: FontSize.Small
            textStyle.color: Color.create("#d3d6e0")
            horizontalAlignment: HorizontalAlignment.Center
        }
    }
}
