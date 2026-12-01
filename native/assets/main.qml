import bb.cascades 1.4
import Bili10 1.0
NavigationPane {
    id: browser
    property bool searchVisible: false
    property bool initialized: false
    Page {
        Container {
            leftPadding: 12
            rightPadding: 12
            topPadding: 4
            Container {
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                DropDown {
                    id: feed
                    title: "浏览"
                    selectedIndex: bili.feedIndex
                    layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                    Option { text: "我的推荐" }
                    Option { text: "B站观看历史" }
                    Option { text: "收藏" }
                    Option { text: "关注动态" }
                    Option { text: "本机最近" }
                    Option { text: "热门视频" }
                    onSelectedIndexChanged: {
                        if (browser.initialized && selectedIndex >= 0 && selectedIndex != bili.feedIndex) bili.selectFeed(selectedIndex);
                    }
                }
                Button {
                    text: "搜索"; preferredWidth: 96; minWidth: 0
                    onClicked: { browser.searchVisible = !browser.searchVisible; if (browser.searchVisible) query.requestFocus(); }
                }
                Button { text: "我的"; preferredWidth: 96; minWidth: 0; onClicked: bili.openAccount() }
                Button {
                    text: bili.busy ? "加载中" : "更多"
                    preferredWidth: 108; minWidth: 0
                    enabled: !bili.busy && bili.hasMore
                    onClicked: bili.more()
                }
            }
            Container {
                visible: browser.searchVisible
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                TextField {
                    id: query
                    hintText: "搜索关键词 / BV号"
                    layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                }
                Button { text: "查找"; preferredWidth: 108; minWidth: 0; onClicked: { bili.search(query.text, false); browser.searchVisible = false; } }
            }
            Container {
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                Label {
                    text: bili.busy ? bili.status : (bili.listTitle + " · " + bili.itemCount + " 条")
                    textStyle.fontSize: FontSize.XSmall
                    layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                }
                Button { text: "取消"; visible: bili.busy; preferredWidth: 96; minWidth: 0; onClicked: bili.cancel() }
                Button { text: "换一批"; visible: !bili.busy && bili.feedIndex === 0; preferredWidth: 108; minWidth: 0; onClicked: bili.recommendations(false) }
            }
            Label {
                text: bili.status
                visible: !bili.busy && /失败|错误|无效|超时|请先|接口|没有|超过|不支持|不可用|无法|尚未/.test(bili.status)
                multiline: true
                textStyle.fontSize: FontSize.XSmall
            }
            ListView {
                id: videoList
                dataModel: bili.videosModel
                layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                listItemComponents: [
                    ListItemComponent {
                        type: ""
                        Container {
                            preferredHeight: 148
                            topPadding: 8
                            bottomPadding: 4
                            Container {
                                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                                WebImage {
                                    url: ListItemData.pic || ""
                                    preferredWidth: 196
                                    preferredHeight: 112
                                    scalingMethod: ScalingMethod.AspectFill
                                }
                                Container {
                                    leftPadding: 14
                                    layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                                    Label {
                                        text: ListItemData.title
                                        multiline: true
                                        autoSize.maxLineCount: 2
                                        preferredHeight: 60
                                        textStyle.fontSize: FontSize.Small
                                    }
                                    Label { text: ListItemData.author || ""; textStyle.fontSize: FontSize.XSmall }
                                    Label { text: ListItemData.subtitle || ""; textStyle.fontSize: FontSize.XSmall }
                                }
                            }
                            Divider {}
                        }
                    }
                ]
                onTriggered: {
                    var item = dataModel.data(indexPath);
                    if (item && item.bvid) bili.load(item.bvid);
                }
                attachedObjects: [
                    ListScrollStateHandler {
                        onAtEndChanged: { if (atEnd && !bili.busy && bili.hasMore) bili.more(); }
                    }
                ]
            }
        }
        shortcuts: [
            Shortcut { key: "s"; onTriggered: { browser.searchVisible = true; query.requestFocus(); } },
            Shortcut { key: "m"; onTriggered: bili.openAccount() },
            Shortcut { key: "h"; onTriggered: bili.showHistory() },
            Shortcut { key: "r"; onTriggered: bili.selectFeed(bili.feedIndex) },
            Shortcut { key: "t"; onTriggered: videoList.scrollToPosition(ScrollPosition.Beginning, ScrollAnimation.None) }
        ]
    }
    onCreationCompleted: { browser.initialized = true; bili.selectFeed(0); account.refresh(); }
}
