import bb.cascades 1.4
Page {
    function stopPlayback() { account.cancelLogin(); }
    ScrollView {
        Container {
            leftPadding: 24
            rightPadding: 24
            topPadding: 16
            Label { text: "我的哔哩哔哩"; textStyle.base: SystemDefaults.TextStyles.TitleText }
            Label { text: account.name; visible: account.loggedIn; textStyle.fontSize: FontSize.Medium }
            Label { text: account.status; multiline: true; textStyle.fontSize: FontSize.Small }
            Container {
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                Button { text: "B站观看历史"; onClicked: bili.showHistory() }
                Button { text: "本机最近"; onClicked: bili.showRecent() }
            }
            ImageView {
                imageSource: account.qrImage
                visible: account.qrImage.length > 0
                preferredWidth: 440
                preferredHeight: 440
                scalingMethod: ScalingMethod.AspectFit
                horizontalAlignment: HorizontalAlignment.Center
            }
            Button { text: "扫码登录 / 刷新二维码"; enabled: !account.busy; onClicked: account.login() }
            Button { text: "检查登录状态"; enabled: !account.busy; onClicked: account.refresh() }
            Button { text: "退出本机登录"; visible: account.loggedIn; onClicked: account.logout() }
            Label {
                text: "使用另一台设备的哔哩哔哩扫码并确认。登录状态仅保存在此应用的手机私有目录。"
                multiline: true
                textStyle.fontSize: FontSize.XSmall
            }
        }
    }
}
