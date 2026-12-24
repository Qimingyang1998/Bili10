import bb.cascades 1.4

Dialog {
    id: guide
    onOpened: shade.requestFocus()
    Container {
        id: shade
        focusPolicy: FocusPolicy.KeyAndTouch
        layout: DockLayout {}
        horizontalAlignment: HorizontalAlignment.Fill
        verticalAlignment: VerticalAlignment.Fill
        background: Color.create("#aa000000")
        keyListeners: [ KeyListener { onKeyPressed: guide.close() } ]
        gestureHandlers: [ TapHandler { onTapped: guide.close() } ]
        Container {
            horizontalAlignment: HorizontalAlignment.Center
            verticalAlignment: VerticalAlignment.Center
            preferredWidth: 1220
            background: Color.create("#202329")
            leftPadding: 52
            rightPadding: 52
            topPadding: 36
            bottomPadding: 36
            Label { text: "Bili10  ·  Passport"; textStyle.fontSize: FontSize.Small }
            Label { text: "浏览      S  频道侧栏"; textStyle.color: Color.create("#ff94af") }
            Label { text: "空格  搜索     回车  提交     Esc  收起搜索" }
            Label { text: "R  刷新     N  更多     T  顶部     B  底部" }
            Label { text: "W  推荐     P  热门     F  收藏     D  动态" }
            Label { text: "H  历史     L  最近     M  我的     X  取消加载" }
            Label { text: "播放     C  评论     B  弹幕     N  更多评论"; textStyle.color: Color.create("#ff94af") }
            Label { text: "空格  播放或暂停     F  全屏     I  简介" }
            Label { text: "A / D  后退或前进 15 秒，按住连续跳转" }
            Label { text: "Q / P  后退或前进 10 秒     Esc  返回" }
            Label { text: "我的     M  返回     R  检查登录     H / L  历史或最近"; textStyle.fontSize: FontSize.Small }
            Label { text: "Z  快捷键一览     按任意键或轻点关闭"; textStyle.fontSize: FontSize.Small }
        }
    }
}
