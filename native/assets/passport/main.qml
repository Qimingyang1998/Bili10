import bb.cascades 1.4
import bb.system 1.0
import Bili10 1.0
TabbedPane {
    id: shell
    showTabsOnActionBar: false
    builtInShortcutsEnabled: false
    peekEnabled: browser.top === home
    property int pending: -1
    property bool compact: bili.compactGrid()
    function sidebar() {
        var showing = sidebarVisualState === SidebarVisualState.VisibleFull;
        sidebarState = SidebarState.Hidden;
        if (!showing) reveal.start();
    }
    function dispatch(index) {
        if (index === 6) { bili.openAccount(); return; }
        if (index === 7) { browser.setSearch(true); return; }
        if (index === 8) { browser.topList(); bili.refreshList(); return; }
        browser.setSearch(false);
        browser.switchFeed(index);
    }
    function navigate(index) {
        pending = index;
        if (browser.top !== home) bili.back();
        else choose.start();
    }
    onActiveTabChanged: {
        if (activeTab && activeTab !== current) navigate(activeTab.destination);
    }
    Menu.definition: MenuDefinition {
        actions: [
            ActionItem { title: "搜索"; imageSource: "asset:///passport/icons/search.png"; onTriggered: shell.navigate(7) },
            ActionItem { title: "刷新"; imageSource: "asset:///passport/icons/refresh.png"; onTriggered: shell.navigate(8) },
            ActionItem { title: "我的"; imageSource: "asset:///passport/icons/person.png"; onTriggered: shell.navigate(6) }
        ]
        settingsAction: SettingsActionItem { onTriggered: prefs.open() }
        helpAction: HelpActionItem { title: "快捷键一览"; onTriggered: bili.showKeys() }
    }
    attachedObjects: [
        QTimer { id: reveal; singleShot: true; interval: 0; onTimeout: shell.sidebarState = SidebarState.VisibleFull },
        QTimer {
            id: choose
            singleShot: true
            interval: 0
            onTimeout: {
                shell.activeTab = current;
                shell.sidebarState = SidebarState.Hidden;
                var index = shell.pending;
                shell.pending = -1;
                if (index >= 0) shell.dispatch(index);
            }
        },
        KeyGuide { id: guide },
        SystemToast { id: hint; body: "短按空格搜索，按 Z 查看快捷键" },
        Dialog {
            id: prefs
            Container {
                horizontalAlignment: HorizontalAlignment.Center
                verticalAlignment: VerticalAlignment.Center
                background: Color.create("#24252b")
                preferredWidth: 1000
                leftPadding: 48
                rightPadding: 48
                topPadding: 40
                bottomPadding: 40
                Label { text: "首页布局"; textStyle.fontWeight: FontWeight.Bold }
                Label { text: "Bili10  ·  Passport"; textStyle.fontSize: FontSize.Small }
                Container {
                    layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                    IconTap {
                        iconName: "grid2"
                        background: shell.compact ? Color.Transparent : Color.create("#99405d")
                        onTapped: { shell.compact = false; bili.saveGrid(false); prefs.close(); }
                    }
                    IconTap {
                        iconName: "grid3"
                        background: shell.compact ? Color.create("#99405d") : Color.Transparent
                        onTapped: { shell.compact = true; bili.saveGrid(true); prefs.close(); }
                    }
                    IconTap { iconName: "close"; onTapped: prefs.close() }
                }
            }
        }
    ]
    Tab {
        id: current
        title: bili.listTitle || "Bili10"
        description: "当前浏览"
        imageSource: "asset:///icon.png"
        NavigationPane {
            id: browser
            property bool searchVisible: false
            function setSearch(open) {
                searchVisible = open;
                if (open) query.requestFocus();
                else body.requestFocus();
            }
            function submit() {
                if (bili.busy || !query.text.trim()) return;
                bili.search(query.text, false);
                setSearch(false);
            }
            function topList() { videoList.scrollToPosition(ScrollPosition.Beginning, ScrollAnimation.None); }
            function switchFeed(index) {
                topList();
                bili.selectFeed(index);
            }
            function homeFocus() {
                if (searchVisible) query.requestFocus();
                else body.requestFocus();
            }
            Page {
                id: home
                actionBarVisibility: ChromeVisibility.Hidden
                builtInShortcutsEnabled: false
                keyListeners: [
                    PassportKeys {
                        editing: browser.searchVisible
                        onAction: {
                            if (letter === "escape") browser.setSearch(false);
                            else if (letter === " ") browser.setSearch(true);
                            else if (letter === "s") shell.sidebar();
                            else if (letter === "m") bili.openAccount();
                            else if (letter === "t") browser.topList();
                            else if (letter === "b") videoList.scrollToPosition(ScrollPosition.End, ScrollAnimation.None);
                            else if (letter === "r" && !bili.busy) { browser.topList(); bili.refreshList(); }
                            else if (letter === "n" && bili.hasMore && !bili.busy) bili.more();
                            else if (letter === "x" && bili.busy) bili.cancel();
                            else if ("whfdlp".indexOf(letter) >= 0) browser.switchFeed("whfdlp".indexOf(letter));
                            else if (/^[a-z]$/.test(letter)) { hint.show(); }
                        }
                    }
                ]
                Container {
                    id: body
                    focusPolicy: FocusPolicy.KeyAndTouch
                    property real lastY: 0
                    property real delta: 0
                    property bool moving: false
                    eventHandlers: [
                        TouchKeyboardHandler {
                            onTouch: {
                                if (browser.searchVisible) return;
                                if (event.touchType === TouchType.Down) {
                                    body.lastY = event.screenY; body.delta = 0; body.moving = false;
                                } else if (event.touchType === TouchType.Move) {
                                    body.delta += event.screenY - body.lastY;
                                    body.lastY = event.screenY;
                                    if (Math.abs(body.delta) < (body.moving ? 12 : 40)) return;
                                    body.moving = true;
                                    videoList.scroll(-body.delta * 2.5, ScrollAnimation.None);
                                    body.delta = 0;
                                }
                            }
                        }
                    ]
                    leftPadding: 28
                    rightPadding: 28
                    background: Color.create("#101115")
                    topPadding: 8
                    Container {
                        layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                        IconTap { iconName: "menu"; onTapped: shell.sidebar() }
                        Label {
                            text: bili.listTitle || "Bili10"
                            textStyle.fontWeight: FontWeight.Bold
                            textStyle.fontSize: FontSize.Large
                            textStyle.color: Color.create("#ff94af")
                            verticalAlignment: VerticalAlignment.Center
                            layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                        }
                        Label {
                            text: bili.busy ? "加载中" : (bili.itemCount + " 条")
                            textStyle.fontSize: FontSize.XSmall
                            textStyle.color: Color.create("#aeb2bd")
                            verticalAlignment: VerticalAlignment.Center
                        }
                        IconTap { iconName: browser.searchVisible ? "close" : "search"; onTapped: browser.setSearch(!browser.searchVisible) }
                        IconTap {
                            iconName: bili.busy ? "close" : "refresh"
                            onTapped: {
                                if (bili.busy) bili.cancel();
                                else if (bili.feedIndex === 0 && bili.listTitle === "我的推荐") { browser.topList(); bili.recommendations(false); }
                                else { browser.topList(); bili.refreshList(); }
                            }
                        }
                        IconTap { iconName: "person"; onTapped: bili.openAccount() }
                    }
                    Container {
                        visible: browser.searchVisible
                        layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                        TextField {
                            id: query
                            hintText: "输入关键词或 BV 号，回车搜索"
                            maximumLength: 100
                            input.submitKey: SubmitKey.Search
                            input.onSubmitted: browser.submit()
                            layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                        }
                        IconTap { iconName: "search"; onTapped: browser.submit() }
                    }
                    Label {
                        text: bili.status
                        visible: bili.itemCount === 0 || /失败|错误|无效|超时|请先|接口|没有|超过|不支持|不可用|无法|尚未/.test(bili.status)
                        multiline: true
                        textStyle.fontSize: FontSize.XSmall
                    }
                    ListView {
                        id: videoList
                        builtInShortcutsEnabled: false
                        dataModel: bili.videosModel
                        layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                        property bool compactGrid: shell.compact
                        layout: GridListLayout {
                            columnCount: shell.compact ? 3 : 2
                            cellAspectRatio: shell.compact ? 0.98 : 1.13
                            horizontalCellSpacing: 24
                            verticalCellSpacing: 26
                        }
                        listItemComponents: [
                            ListItemComponent {
                                type: ""
                                Container {
                                    id: tile
                                    property bool dense: tile.ListItem.view ? tile.ListItem.view.compactGrid : false
                                    background: tile.ListItem.active ? Color.create("#442d38") : Color.create("#1b1c21")
                                    horizontalAlignment: HorizontalAlignment.Fill
                                    verticalAlignment: VerticalAlignment.Fill
                                    Container {
                                        layout: DockLayout {}
                                        preferredHeight: tile.dense ? 246 : 380
                                        minHeight: preferredHeight
                                        maxHeight: preferredHeight
                                        horizontalAlignment: HorizontalAlignment.Fill
                                        background: Color.create("#292b32")
                                        WebImage {
                                            url: ListItemData.pic || ""
                                            horizontalAlignment: HorizontalAlignment.Fill
                                            verticalAlignment: VerticalAlignment.Fill
                                            scalingMethod: ScalingMethod.AspectFill
                                        }
                                        Container {
                                            visible: !!ListItemData.subtitle
                                            background: Color.create("#b0000000")
                                            horizontalAlignment: HorizontalAlignment.Right
                                            verticalAlignment: VerticalAlignment.Bottom
                                            leftPadding: 14
                                            rightPadding: 14
                                            Label { text: ListItemData.subtitle || ""; textStyle.fontSize: FontSize.XSmall }
                                        }
                                    }
                                    Container {
                                        leftPadding: 18
                                        rightPadding: 18
                                        topPadding: 12
                                        Label {
                                            text: ListItemData.title
                                            multiline: true
                                            autoSize.maxLineCount: 2
                                            textStyle.fontSize: tile.dense ? FontSize.Small : FontSize.Medium
                                            preferredHeight: tile.dense ? 104 : 122
                                            horizontalAlignment: HorizontalAlignment.Fill
                                        }
                                        Label {
                                            text: ListItemData.author || ""
                                            textStyle.color: Color.create("#c4c6d1")
                                            textStyle.fontSize: FontSize.XSmall
                                        }
                                    }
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
            }
            onCreationCompleted: {
                bili.keysRequested.connect(function () { guide.open(); });
                bili.homeVisible.connect(function () {
                    homeFocus();
                    if (shell.pending >= 0) choose.start();
                });
                body.requestFocus();
                bili.selectFeed(0);
                account.refresh();
            }
        }
    }
    Tab {
        property int destination: 0
        title: "推荐"
        description: "W   为你推荐"
        imageSource: "asset:///passport/icons/home.png"
        Page {}
    }
    Tab {
        property int destination: 5
        title: "热门"
        description: "P   热门视频"
        imageSource: "asset:///passport/icons/hot.png"
        Page {}
    }
    Tab {
        property int destination: 3
        title: "关注动态"
        description: "D   关注的 UP 主"
        imageSource: "asset:///passport/icons/feed.png"
        Page {}
    }
    Tab {
        property int destination: 2
        title: "收藏"
        description: "F   我的收藏"
        imageSource: "asset:///passport/icons/star.png"
        Page {}
    }
    Tab {
        property int destination: 1
        title: "观看历史"
        description: "H   哔哩哔哩"
        imageSource: "asset:///passport/icons/history.png"
        Page {}
    }
    Tab {
        property int destination: 4
        title: "本机最近"
        description: "L   在这台手机上打开过"
        imageSource: "asset:///passport/icons/recent.png"
        Page {}
    }
    Tab {
        property int destination: 6
        title: "我的"
        description: "M   账号与登录"
        imageSource: "asset:///passport/icons/person.png"
        Page {}
    }
}
