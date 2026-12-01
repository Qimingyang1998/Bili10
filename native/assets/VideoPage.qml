import bb.cascades 1.4
import bb.multimedia 1.0
import Bili10 1.0
Page {
    id: detail
    property bool cinema: false
    property bool showDescription: false
    property bool initializing: true
    property bool scrubbing: false
    property bool syncingSlider: false
    property bool sourceFailed: false
    property bool downloadFirst: false
    property real videoWidth: 696
    property real videoAspect: Number(player.videoDimensions.width) > 0 && Number(player.videoDimensions.height) > 0 ? Number(player.videoDimensions.width) / Number(player.videoDimensions.height) : 16 / 9
    property real pendingSeek: -1
    property real seekPendingUntil: 0
    property real displayPosition: pendingSeek >= 0 ? pendingSeek : Number(player.position || 0)
    function syncTimeline() {
        if (initializing || scrubbing) return;
        syncingSlider = true;
        timeline.value = Math.max(0, Math.min(Number(player.duration || 0), displayPosition));
        syncingSlider = false;
    }
    function stopPlayback() {
        pendingSeek = -1; seekPendingUntil = 0;
        bili.stopMedia();
        player.reset();
        if (bili.busy) bili.cancel();
    }
    function refreshParts() {
        initializing = true;
        stopPlayback(); parts.removeAll();
        var titles = bili.partTitles;
        for (var i = 0; i < titles.length; ++i) {
            var option = optionDefinition.createObject();
            option.text = titles[i]; parts.add(option);
        }
        if (titles.length > 0) parts.selectedIndex = 0;
        playbackStatus.text = ""; cinema = false; showDescription = false;
        sourceFailed = false; downloadFirst = false; scrubbing = false;
        initializing = false;
        syncTimeline();
    }
    function togglePlayback() {
        if (player.sourceUrl.toString() === "") return;
        if (player.mediaState === MediaState.Started) player.pause();
        else player.play();
    }
    function timeLabel(ms) {
        var seconds = Math.max(0, Math.floor(Number(ms || 0) / 1000));
        return Math.floor(seconds / 60) + ":" + (seconds % 60 < 10 ? "0" : "") + (seconds % 60);
    }
    function startSelected() {
        if (initializing || parts.selectedIndex < 0 || bili.busy) return;
        pendingSeek = -1; seekPendingUntil = 0;
        bili.stopMedia(); player.reset();
        sourceFailed = false; playbackStatus.text = "";
        bili.playPart(parts.selectedIndex, quality.selectedValue, downloadFirst);
    }
    function playSelection() {
        if (bili.busy) { bili.cancel(); return; }
        if (player.sourceUrl.toString() !== "" && !sourceFailed) togglePlayback();
        else startSelected();
    }
    function seekTo(ms) {
        if (!player.seekable || Number(player.duration) <= 0) { bili.stopSeekHold(); return; }
        var target = Math.max(0, Math.min(Number(player.duration), Math.round(ms)));
        pendingSeek = target; seekPendingUntil = Date.now() + 8000;
        syncTimeline();
        var result = player.seekTime(target);
        if (typeof result === "number" && result !== 0) {
            pendingSeek = -1; seekPendingUntil = 0;
            syncTimeline();
            playbackStatus.text = "跳转失败，错误码：" + result;
            bili.stopSeekHold();
        }
    }
    function seekRelative(ms) {
        var current = pendingSeek >= 0 ? pendingSeek : Number(player.position || 0);
        var target = Math.max(0, Math.min(Number(player.duration), current + ms));
        if (target !== current) seekTo(target);
    }
    ScrollView {
        scrollViewProperties.scrollMode: detail.scrubbing ? ScrollMode.None : ScrollMode.Vertical
        Container {
            leftPadding: 12; rightPadding: 12; topPadding: 4
            Label {
                text: bili.title
                visible: !detail.cinema
                multiline: true; autoSize.maxLineCount: 2
                textStyle.fontSize: FontSize.Small
            }
            Container {
                id: videoFrame
                layout: DockLayout {}
                background: Color.Black
                horizontalAlignment: HorizontalAlignment.Fill
                preferredHeight: Math.min(detail.videoWidth / detail.videoAspect, detail.cinema ? 540 : 405)
                minHeight: preferredHeight
                maxHeight: preferredHeight
                attachedObjects: [
                    LayoutUpdateHandler {
                        onLayoutFrameChanged: {
                            if (layoutFrame.width > 0) detail.videoWidth = layoutFrame.width;
                        }
                    }
                ]
                ForeignWindowControl {
                    id: surface
                    windowId: "bili10Video"
                    visible: boundToWindow
                    horizontalAlignment: HorizontalAlignment.Center
                    verticalAlignment: VerticalAlignment.Center
                    preferredWidth: Math.min(detail.videoWidth, videoFrame.preferredHeight * detail.videoAspect)
                    preferredHeight: preferredWidth / detail.videoAspect
                    minWidth: preferredWidth; maxWidth: preferredWidth
                    minHeight: preferredHeight; maxHeight: preferredHeight
                    updatedProperties: WindowProperty.Size | WindowProperty.Position | WindowProperty.Visible
                }
                WebImage {
                    url: bili.cover
                    visible: !surface.boundToWindow
                    horizontalAlignment: HorizontalAlignment.Fill
                    verticalAlignment: VerticalAlignment.Fill
                    scalingMethod: ScalingMethod.AspectFit
                }
            }
            Slider {
                id: timeline
                horizontalAlignment: HorizontalAlignment.Fill
                fromValue: 0
                toValue: Math.max(1, Number(player.duration || 0))
                enabled: player.seekable && Number(player.duration) > 0
                onTouch: {
                    if (event.isDown()) { bili.stopSeekHold(); detail.scrubbing = true; }
                    else if (event.isUp()) detail.scrubbing = false;
                    else if (event.isCancel()) { detail.scrubbing = false; detail.syncTimeline(); }
                }
                onValueChanged: {
                    if (!detail.syncingSlider && enabled) detail.seekTo(value);
                }
            }
            Label {
                text: detail.timeLabel(detail.scrubbing ? timeline.immediateValue : detail.displayPosition) + " / " + detail.timeLabel(player.duration)
                textStyle.fontSize: FontSize.XSmall
            }
            Container {
                visible: !detail.cinema
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                DropDown {
                    id: parts; title: "分P"; enabled: !bili.busy
                    layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                    onSelectedIndexChanged: { if (!detail.initializing && selectedIndex >= 0) detail.startSelected(); }
                }
                DropDown {
                    id: quality; title: "画质"; enabled: !bili.busy
                    layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                    Option { text: "360P"; value: 16; selected: true }
                    Option { text: "480P"; value: 32 }
                    onSelectedValueChanged: { if (!detail.initializing) detail.startSelected(); }
                }
            }
            Container {
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                Button { text: bili.busy ? "取消" : "播放/暂停"; onClicked: detail.playSelection() }
                Button { text: "−10秒"; enabled: player.seekable; onClicked: detail.seekRelative(-10000) }
                Button { text: "+10秒"; enabled: player.seekable; onClicked: detail.seekRelative(10000) }
            }
            Label {
                text: "A 后退 / D 前进，每步15秒；按住连续跳转"
                textStyle.fontSize: FontSize.XSmall
            }
            Label {
                text: bili.downloadProgress >= 0 ? ("完整缓存 " + bili.downloadProgress + "%") : bili.status
                visible: bili.busy || /失败|错误|超时|接口|不支持|无法/.test(bili.status)
                multiline: true; textStyle.fontSize: FontSize.XSmall
            }
            Label { id: playbackStatus; visible: text.length > 0; multiline: true; textStyle.fontSize: FontSize.XSmall }
            Label {
                text: "当前流暂不能跳转，可改用完整缓存播放"
                visible: !player.seekable && Number(player.duration) > 0
                multiline: true; textStyle.fontSize: FontSize.XSmall
            }
            Button {
                text: "改用完整缓存播放"
                visible: detail.sourceFailed || (!player.seekable && Number(player.duration) > 0)
                onClicked: { detail.downloadFirst = true; detail.startSelected(); }
            }
            Container {
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                Button { text: detail.cinema ? "退出影院" : "影院"; onClicked: detail.cinema = !detail.cinema }
                Button { text: detail.showDescription ? "收起简介" : "简介"; onClicked: detail.showDescription = !detail.showDescription }
            }
            Label { text: bili.author + "\n" + bili.description; visible: detail.showDescription && !detail.cinema; multiline: true; textStyle.fontSize: FontSize.XSmall }
        }
    }
    shortcuts: [
        Shortcut { key: "Space"; onTriggered: detail.togglePlayback() },
        Shortcut { key: "q"; onTriggered: detail.seekRelative(-10000) },
        Shortcut { key: "p"; onTriggered: detail.seekRelative(10000) },
        Shortcut { key: "f"; onTriggered: detail.cinema = !detail.cinema }
    ]
    attachedObjects: [
        AsyncPlayer {
            id: player
            windowId: surface.windowId
            windowGroupId: surface.windowGroup
            onDurationChanged: detail.syncTimeline()
            onPositionChanged: {
                if (detail.pendingSeek >= 0) {
                    if (Math.abs(Number(player.position) - detail.pendingSeek) <= 1500 || Date.now() >= detail.seekPendingUntil) {
                        detail.pendingSeek = -1;
                    } else {
                        detail.syncTimeline();
                        return;
                    }
                }
                detail.syncTimeline();
            }
            onError: { bili.stopSeekHold(); detail.pendingSeek = -1; detail.syncTimeline(); detail.sourceFailed = true; playbackStatus.text = "播放器错误码：" + player.mediaError; }
        },
        ComponentDefinition { id: optionDefinition; Option {} }
    ]
    onCreationCompleted: {
        bili.seekStep.connect(function (milliseconds) { detail.seekRelative(milliseconds); });
        bili.mediaReady.connect(function () {
            player.sourceUrl = bili.mediaUrl;
            detail.sourceFailed = false; playbackStatus.text = ""; player.play();
        });
    }
}
