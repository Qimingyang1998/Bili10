import bb.cascades 1.4
import bb.multimedia 1.0
import bb.system 1.0
import Bili10 1.0
Page {
    id: detail
    property bool cinema: false
    property bool reading: false
    property int lastSecond: -1
    property bool running: player.mediaState === MediaState.Started
    onRunningChanged: { if (!running && discussion.enabled) resetLines(); }
    function resetLines() {
        firstLane.clearLine(); secondLane.clearLine(); lastSecond = -1;
    }
    function tick() {
        if (!discussion.enabled || !running || pendingSeek >= 0 || scrubbing) return;
        var sec = Math.floor(Number(player.position) / 1000);
        if (lastSecond === sec) return;
        if (sec < lastSecond || sec - lastSecond > 2) resetLines();
        var begin = lastSecond < 0 ? sec : lastSecond + 1;
        lastSecond = sec;
        for (var t = begin; t <= sec; ++t) {
            var msg = discussion.bullet(t);
            if (!msg) continue;
            if (sec - firstLane.began >= 7) firstLane.launch(msg, sec);
            else if (sec - secondLane.began >= 7) secondLane.launch(msg, sec);
        }
    }
    function commentsView(open) {
        cinema = false;
        reading = open;
        if (open) panel.sortBy(discussion.latest);
        else videoBody.requestFocus();
    }
    actionBarVisibility: ChromeVisibility.Hidden
    property real screenHeight: 1440
    property real resumeAt: -1
    property bool adjustingQuality: false
    function updateQuality(requested, actual, formats, accepted) {
        adjustingQuality = true;
        var codes = [16, 32, 64, 80];
        var labels = ["360P", "480P", "720P", "1080P"];
        for (var i = 0; i < formats.length; ++i) {
            var f = formats[i], code = Number(f.quality);
            var name = (f.new_description || "") + " " + (f.display_desc || "") + " " + (f.format || "");
            if (code > 0 && codes.indexOf(code) < 0 && /1440p|2160p|4k/i.test(name)) {
                codes.push(code);
                labels.push(/1440p/i.test(name) ? "1440P" : "2160P");
            }
        }
        if (codes.indexOf(120) < 0 && (accepted.indexOf(120) >= 0 || actual === 120)) {
            codes.push(120); labels.push("2160P");
        }
        if (codes.indexOf(actual) < 0) { codes.push(actual); labels.push("原始档位 " + actual); }
        quality.removeAll();
        for (var j = 0; j < codes.length; ++j) {
            var option = optionDefinition.createObject();
            option.text = labels[j]; option.value = codes[j]; quality.add(option);
        }
        quality.selectedIndex = codes.indexOf(actual);
        adjustingQuality = false;
        if (requested !== actual) playbackStatus.text = "当前片源或账号仅返回 " + labels[codes.indexOf(actual)];
    }
    property bool showDescription: false
    property bool initializing: true
    property bool scrubbing: false
    property bool syncingSlider: false
    property bool sourceFailed: false
    property bool downloadFirst: false
    property real videoWidth: 1440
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
        reading = false; resetLines();
        pendingSeek = -1; seekPendingUntil = 0;
        bili.stopMedia();
        player.reset();
        if (bili.busy) bili.cancel();
    }
    function refreshParts() {
        initializing = true;
        viewport.scrollToPoint(0, 0, ScrollAnimation.None);
        stopPlayback(); parts.removeAll();
        resumeAt = -1;
        updateQuality(64, 64, [], []);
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
    function startSelected(keepPosition) {
        if (initializing || parts.selectedIndex < 0 || bili.busy) return;
        resumeAt = keepPosition ? displayPosition : -1;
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
        if (discussion.enabled) resetLines();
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
    Container {
        id: videoBody
        focusPolicy: FocusPolicy.KeyAndTouch
        horizontalAlignment: HorizontalAlignment.Fill
        verticalAlignment: VerticalAlignment.Fill
        background: Color.create("#16171e")
        attachedObjects: [
            LayoutUpdateHandler {
                onLayoutFrameChanged: { if (layoutFrame.height > 0) detail.screenHeight = layoutFrame.height; }
            }
        ]
        Container {
            id: videoFrame
            clipContentToBounds: true
            layout: DockLayout {}
            background: Color.Black
            horizontalAlignment: HorizontalAlignment.Fill
            preferredHeight: detail.cinema ? detail.screenHeight : Math.min(detail.videoWidth / detail.videoAspect, detail.screenHeight * 0.59)
            gestureHandlers: [ TapHandler { onTapped: detail.toggleCinema() } ]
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
            Container {
                visible: discussion.enabled
                horizontalAlignment: HorizontalAlignment.Fill
                verticalAlignment: VerticalAlignment.Top
                topPadding: Math.max(16, (videoFrame.preferredHeight - surface.preferredHeight) / 2 + 16)
                BulletLane { id: firstLane; travel: detail.videoWidth }
                BulletLane { id: secondLane; travel: detail.videoWidth; topMargin: 12 }
            }
        }
        CommentPanel {
            id: panel
            visible: detail.reading && !detail.cinema
            layoutProperties: StackLayoutProperties { spaceQuota: 1 }
            onDismissed: detail.commentsView(false)
        }
        ScrollView {
            id: viewport
            visible: !detail.cinema && !detail.reading
            layoutProperties: StackLayoutProperties { spaceQuota: 1 }
            horizontalAlignment: HorizontalAlignment.Fill
            scrollViewProperties.scrollMode: ScrollMode.Vertical
            Container {
                horizontalAlignment: HorizontalAlignment.Fill
                leftPadding: 48
                rightPadding: 48
                topPadding: 32
                bottomPadding: 12
                Container {
                    layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                    Container {
                        layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                        verticalAlignment: VerticalAlignment.Center
                        Label {
                            text: bili.title
                            multiline: true
                            autoSize.maxLineCount: detail.showDescription ? 8 : 2
                            textStyle.fontWeight: FontWeight.Bold
                            textStyle.fontSize: FontSize.Large
                        }
                        Label {
                            text: bili.author
                            textStyle.color: Color.create("#ff98b4")
                            textStyle.fontSize: FontSize.Small
                        }
                    }
                    DropDown {
                        id: quality; enabled: !bili.busy
                        preferredWidth: 302
                        minWidth: 0
                        verticalAlignment: VerticalAlignment.Center
                        onSelectedValueChanged: {
                            if (!detail.initializing && !detail.adjustingQuality && selectedIndex >= 0) detail.startSelected(true);
                        }
                    }
                    IconTap {
                        iconName: "info"
                        opacity: detail.showDescription ? 1 : 0.7
                        onTapped: detail.toggleInfo()
                    }
                }
                DropDown {
                    id: parts
                    visible: bili.partTitles.length > 1
                    title: "分集"
                    enabled: !bili.busy
                    horizontalAlignment: HorizontalAlignment.Fill
                    onSelectedIndexChanged: { if (!detail.initializing && selectedIndex >= 0) detail.startSelected(); }
                }
                Label { text: bili.description; visible: detail.showDescription; multiline: true; textStyle.fontSize: FontSize.Small }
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
                IconTap {
                    iconName: "download"
                    visible: detail.sourceFailed || (!player.seekable && Number(player.duration) > 0)
                    onTapped: { detail.downloadFirst = true; detail.startSelected(true); }
                }
            }
        }
        Container {
            visible: !detail.cinema && !detail.reading
            horizontalAlignment: HorizontalAlignment.Fill
            leftPadding: 42
            rightPadding: 42
            bottomPadding: 32
            Container {
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                Label {
                    text: detail.timeLabel(detail.scrubbing ? timeline.immediateValue : detail.displayPosition)
                    textStyle.fontSize: FontSize.Small
                    textStyle.color: Color.create("#ffabc1")
                    verticalAlignment: VerticalAlignment.Center
                }
                Slider {
                    id: timeline
                    layoutProperties: StackLayoutProperties { spaceQuota: 1 }
                    verticalAlignment: VerticalAlignment.Center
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
                    text: detail.timeLabel(player.duration)
                    textStyle.fontSize: FontSize.Small
                    textStyle.color: Color.create("#bcc0cc")
                    verticalAlignment: VerticalAlignment.Center
                }
            }
            Container {
                layout: StackLayout { orientation: LayoutOrientation.LeftToRight }
                horizontalAlignment: HorizontalAlignment.Fill
                topPadding: 12
                IconTap { iconName: "return"; preferredWidth: 136; preferredHeight: 160; glyphSize: 84; onTapped: bili.back() }
                IconTap { iconName: "comments"; onTapped: detail.commentsView(true) }
                Container { layoutProperties: StackLayoutProperties { spaceQuota: 1 } }
                IconTap {
                    iconName: "rewind10"
                    glyphSize: 106
                    preferredWidth: 166
                    preferredHeight: 166
                    opacity: player.seekable ? 1 : 0.35
                    onTapped: { if (player.seekable) detail.seekRelative(-10000); }
                }
                Container { layoutProperties: StackLayoutProperties { spaceQuota: 1 } }
                IconTap {
                    iconName: bili.busy ? "cancel-round" : (player.mediaState === MediaState.Started ? "pause-round" : "start-round")
                    glyphSize: 174
                    preferredHeight: 192
                    preferredWidth: 192
                    onTapped: detail.playSelection()
                }
                Container { layoutProperties: StackLayoutProperties { spaceQuota: 1 } }
                IconTap {
                    iconName: "forward10"
                    glyphSize: 106
                    preferredWidth: 166
                    preferredHeight: 166
                    opacity: player.seekable ? 1 : 0.35
                    onTapped: { if (player.seekable) detail.seekRelative(10000); }
                }
                Container { layoutProperties: StackLayoutProperties { spaceQuota: 1 } }
                IconTap { iconName: discussion.enabled ? "danmu-on" : "danmu"; onTapped: discussion.toggle() }
                IconTap { iconName: "expand"; preferredWidth: 136; preferredHeight: 160; glyphSize: 84; onTapped: detail.toggleCinema() }
            }
        }
    }
    function toggleInfo() {
        reading = false;
        cinema = false;
        showDescription = !showDescription;
        viewport.scrollToPoint(0, 0, ScrollAnimation.None);
    }
    function toggleCinema() {
        cinema = !cinema;
        viewport.scrollToPoint(0, 0, ScrollAnimation.None);
    }
    builtInShortcutsEnabled: false
    keyListeners: [
        PassportKeys {
            onAction: {
                if (letter === " " && !bili.busy) detail.playSelection();
                else if (letter === "q") detail.seekRelative(-10000);
                else if (letter === "p") detail.seekRelative(10000);
                else if (letter === "c") detail.commentsView(!detail.reading);
                else if (letter === "b") discussion.toggle();
                else if (letter === "n" && detail.reading) discussion.more();
                else if (letter === "f") detail.toggleCinema();
                else if (letter === "i") detail.toggleInfo();
                else if (letter === "escape") {
                    if (detail.cinema) detail.toggleCinema();
                    else if (detail.reading) panel.back();
                    else bili.back();
                }
            }
        }
    ]
    attachedObjects: [
        SystemToast { id: toast },
        AsyncPlayer {
            id: player
            windowId: surface.windowId
            windowGroupId: surface.windowGroup
            onChanged: {
                if (detail.resumeAt > 0 && player.seekable && Number(player.duration) > 0) {
                    var destination = detail.resumeAt;
                    detail.resumeAt = -1; detail.seekTo(destination);
                }
            }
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
            onError: { detail.cinema = false; bili.stopSeekHold(); detail.pendingSeek = -1; detail.syncTimeline(); detail.sourceFailed = true; playbackStatus.text = "播放器错误码：" + player.mediaError; }
        },
        ComponentDefinition { id: optionDefinition; Option {} }
    ]
    onCreationCompleted: {
        discussion.notice.connect(function (message) { toast.body = message; toast.show(); });
        discussion.overlayChanged.connect(function () { detail.resetLines(); detail.tick(); });
        player.positionChanged.connect(tick);
        bili.qualityResolved.connect(updateQuality);
        bili.seekStep.connect(function (milliseconds) { detail.seekRelative(milliseconds); });
        bili.mediaReady.connect(function () {
            player.sourceUrl = bili.mediaUrl;
            detail.sourceFailed = false; playbackStatus.text = ""; player.play();
        });
    }
}
