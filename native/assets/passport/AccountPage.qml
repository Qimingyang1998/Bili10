import bb.cascades 1.4
import bb.system 1.0
import Bili10 1.0
Page {
    id: profile
    actionBarVisibility: ChromeVisibility.Hidden
    function scan() {
        if (!account.loggedIn && !account.busy) account.login();
    }
    builtInShortcutsEnabled: false
    keyListeners: [
        PassportKeys {
            onAction: {
                if (letter === "m" || letter === "escape") bili.back();
                else if (letter === "h") bili.showHistory();
                else if (letter === "l") bili.showRecent();
                else if (letter === "f" && account.loggedIn) bili.accountFeed(2);
                else if (letter === "d" && account.loggedIn) bili.accountFeed(3);
                else if (letter === "r" && !account.busy) {
                    if (account.loggedIn) account.refresh();
                    else profile.scan();
                }
            }
        }
    ]
    attachedObjects: [
        SystemDialog {
            id: confirmLogout
            title: "退出本机登录？"
            body: "退出后需要重新扫码登录。"
            confirmButton.label: "退出"
            cancelButton.label: "取消"
            onFinished: { if (result === SystemUiResult.ConfirmButtonSelection) account.logout(); }
        }
    ]
    function stopPlayback() { account.leavePage(); }
    Container {
        background: Color.create("#101115")
        horizontalAlignment: HorizontalAlignment.Fill
        verticalAlignment: VerticalAlignment.Fill
        leftPadding: 44
        rightPadding: 44
        topPadding: 22
        bottomPadding: 26
        Container {
            layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
            IconTap { iconName: "return"; onTapped: bili.back() }
            Label {
                text: account.loggedIn ? "我的" : "扫码登录"
                textStyle.fontSize: FontSize.Large
                textStyle.fontWeight: FontWeight.Bold
                verticalAlignment: VerticalAlignment.Center
                layoutProperties: StackLayoutProperties { spaceQuota: 1 }
            }
            IconTap {
                iconName: "refresh"
                opacity: account.busy ? 0.4 : 1
                onTapped: {
                    if (account.loggedIn && !account.busy) account.refresh();
                    else profile.scan();
                }
            }
        }
        Container {
            visible: account.loggedIn
            horizontalAlignment: HorizontalAlignment.Fill
            topPadding: 46
            Container {
                background: Color.create("#30232e")
                horizontalAlignment: HorizontalAlignment.Fill
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                leftPadding: 48
                rightPadding: 48
                topPadding: 48
                bottomPadding: 48
                Container {
                    layout: DockLayout {}
                    verticalAlignment: VerticalAlignment.Center
                    preferredWidth: 208
                    preferredHeight: 208
                    background: Color.create("#523445")
                    ImageView {
                        imageSource: "asset:///passport/icons/person.png"
                        horizontalAlignment: HorizontalAlignment.Center
                        verticalAlignment: VerticalAlignment.Center
                    }
                    WebImage {
                        url: account.avatar
                        preferredWidth: 208
                        preferredHeight: 208
                        scalingMethod: ScalingMethod.AspectFill
                    }
                }
                Container {
                    leftPadding: 40
                    verticalAlignment: VerticalAlignment.Center
                    layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                    Label {
                        text: account.name
                        textStyle.fontSize: FontSize.Large
                        textStyle.fontWeight: FontWeight.Bold
                        textStyle.color: Color.create("#ff9eb9")
                    }
                    Label {
                        text: "UID  " + account.mid
                        textStyle.fontSize: FontSize.Small
                        textStyle.color: Color.create("#c5bec8")
                    }
                }
                Label {
                    text: account.busy ? "验证中" : "已登录"
                    verticalAlignment: VerticalAlignment.Center
                    textStyle.color: Color.create("#84ddba")
                    textStyle.fontSize: FontSize.Small
                }
            }
            Label {
                visible: account.summary.length > 0
                text: account.summary
                textStyle.color: Color.create("#e4c6d0")
                textStyle.fontSize: FontSize.Small
            }
            Label {
                visible: account.status.indexOf("已登录") !== 0 && !account.busy
                text: account.status
                textStyle.fontSize: FontSize.Small
                multiline: true
            }
            Container {
                topPadding: 36
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                AccountTile { iconName: "history"; caption: "观看历史   H"; feedIndex: 1; rightMargin: 14 }
                AccountTile { iconName: "star"; caption: "我的收藏   F"; feedIndex: 2; leftMargin: 14 }
            }
            Container {
                topPadding: 28
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                AccountTile { iconName: "feed"; caption: "关注动态   D"; feedIndex: 3; rightMargin: 14 }
                AccountTile { iconName: "recent"; caption: "本机最近   L"; feedIndex: 4; leftMargin: 14 }
            }
        }
        Container {
            visible: !account.loggedIn
            horizontalAlignment: HorizontalAlignment.Fill
            topPadding: 32
            Label {
                text: account.scanned ? "已扫码，请在手机上确认" : account.qrImage.length ? "用哔哩哔哩扫一扫" : account.busy ? "正在准备登录…" : "轻点下方图标重新获取"
                textStyle.fontSize: FontSize.Large
                textStyle.fontWeight: FontWeight.Bold
                textStyle.color: account.scanned ? Color.create("#84ddba") : Color.create("#ff9eb9")
                horizontalAlignment: HorizontalAlignment.Center
            }
            Container {
                topMargin: 32
                bottomMargin: 32
                layout: DockLayout {}
                horizontalAlignment: HorizontalAlignment.Center
                preferredWidth: 760
                preferredHeight: 760
                background: account.qrImage.length && !account.scanned ? Color.White : Color.create("#232630")
                gestureHandlers: [ TapHandler { onTapped: { if (!account.qrImage.length) profile.scan(); } } ]
                ImageView {
                    imageSource: account.scanned ? "asset:///passport/icons/person.png" : "asset:///passport/icons/qr.png"
                    visible: !account.qrImage.length || account.scanned
                    preferredWidth: 192
                    preferredHeight: 192
                    horizontalAlignment: HorizontalAlignment.Center
                    verticalAlignment: VerticalAlignment.Center
                }
                ImageView {
                    imageSource: account.qrImage
                    visible: account.qrImage.length > 0 && !account.scanned
                    scalingMethod: ScalingMethod.AspectFit
                    horizontalAlignment: HorizontalAlignment.Center
                    verticalAlignment: VerticalAlignment.Center
                }
            }
            Label {
                text: account.scanned ? "确认后会自动进入账号页" : account.qrImage.length ? "在另一台设备打开哔哩哔哩，扫码后确认登录" : account.status
                horizontalAlignment: HorizontalAlignment.Center
                textStyle.fontSize: FontSize.Small
                multiline: true
            }
            Label {
                text: "R  刷新二维码      M  返回"
                horizontalAlignment: HorizontalAlignment.Center
                textStyle.fontSize: FontSize.XSmall
                textStyle.color: Color.create("#aeb3c1")
            }
        }
        Container { layoutProperties: StackLayoutProperties { spaceQuota: 1 } }
        Container {
            layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
            Label {
                text: "Bili10"
                textStyle.color: Color.create("#ff94af")
                textStyle.fontWeight: FontWeight.Bold
                verticalAlignment: VerticalAlignment.Center
                layoutProperties: StackLayoutProperties { spaceQuota: 1 }
            }
            IconTap { iconName: "logout"; visible: account.loggedIn; onTapped: confirmLogout.show() }
            IconTap { iconName: "recent"; visible: !account.loggedIn; onTapped: bili.showRecent() }
        }
    }
}
