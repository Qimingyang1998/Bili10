import bb.cascades 1.4
Container {
    id: panel
    signal dismissed()
    focusPolicy: FocusPolicy.KeyAndTouch
    builtInShortcutsEnabled: false
    horizontalAlignment: HorizontalAlignment.Fill
    leftPadding: 32
    rightPadding: 32
    property real lastY: 0
    property real delta: 0
    property bool moving: false
    function sortBy(newest) {
        discussion.open(newest);
        replies.scrollToPosition(ScrollPosition.Beginning, ScrollAnimation.None);
        requestFocus();
    }
    function back() {
        if (discussion.inThread) discussion.collapse();
        else dismissed();
    }
    eventHandlers: [
        TouchKeyboardHandler {
            onTouch: {
                if (!panel.visible) return;
                if (event.touchType === TouchType.Down) {
                    panel.lastY = event.screenY; panel.delta = 0; panel.moving = false;
                } else if (event.touchType === TouchType.Move) {
                    panel.delta += event.screenY - panel.lastY;
                    panel.lastY = event.screenY;
                    if (Math.abs(panel.delta) < (panel.moving ? 12 : 40)) return;
                    panel.moving = true;
                    replies.scroll(-panel.delta * 2.5, ScrollAnimation.None);
                    panel.delta = 0;
                }
            }
        }
    ]
    Container {
        layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
        IconTap { iconName: "return"; visible: discussion.inThread; onTapped: panel.back() }
        Label {
            text: discussion.inThread ? "回复" : "热门"
            textStyle.fontWeight: FontWeight.Bold
            textStyle.color: discussion.inThread || !discussion.latest ? Color.create("#ff94af") : Color.White
            verticalAlignment: VerticalAlignment.Center
            gestureHandlers: [ TapHandler { onTapped: { if (!discussion.inThread) panel.sortBy(false); } } ]
        }
        Label {
            visible: !discussion.inThread
            leftMargin: 44
            text: "最新"
            textStyle.color: discussion.latest ? Color.create("#ff94af") : Color.White
            verticalAlignment: VerticalAlignment.Center
            gestureHandlers: [ TapHandler { onTapped: panel.sortBy(true) } ]
        }
        Label {
            text: discussion.status
            textStyle.fontSize: FontSize.XSmall
            textStyle.color: Color.create("#c6c7cf")
            verticalAlignment: VerticalAlignment.Center
            layoutProperties: StackLayoutProperties { spaceQuota: 1 }
        }
        IconTap {
            iconName: "refresh"
            onTapped: { if (discussion.inThread) discussion.more(); else panel.sortBy(discussion.latest); }
        }
        IconTap { iconName: "more"; visible: discussion.hasMore && !discussion.loading; onTapped: discussion.more() }
        IconTap { iconName: "close"; onTapped: panel.dismissed() }
    }
    ListView {
        id: replies
        builtInShortcutsEnabled: false
        dataModel: discussion.rows
        layoutProperties: StackLayoutProperties { spaceQuota: 1 }
        listItemComponents: [
            ListItemComponent {
                type: ""
                Container {
                    topPadding: 12
                    bottomPadding: 12
                    Container {
                        layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                        Label {
                            text: ListItemData.author
                            textStyle.color: Color.create("#ffabc1")
                            textStyle.fontSize: FontSize.Small
                            layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                        }
                        Label {
                            text: ListItemData.likes + " 赞" + (ListItemData.count ? "     " + ListItemData.count + " 回复  ›" : "")
                            textStyle.fontSize: FontSize.XSmall
                            textStyle.color: Color.create("#b8bbca")
                        }
                    }
                    Label { text: ListItemData.body; multiline: true; textStyle.fontSize: FontSize.Small }
                    Divider {}
                }
            }
        ]
        onTriggered: {
            var item = dataModel.data(indexPath);
            if (item && item.count) discussion.expand(item.rid);
        }
    }
}
