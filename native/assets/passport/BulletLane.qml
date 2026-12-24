import bb.cascades 1.4
Container {
    id: lane
    property real travel: 1440
    property int began: -10
    background: Color.create("#99000000")
    horizontalAlignment: HorizontalAlignment.Left
    leftPadding: 14
    rightPadding: 14
    visible: false
    function clearLine() {
        slide.stop();
        visible = false;
        began = -10;
    }
    function launch(value, second) {
        slide.stop();
        caption.text = value;
        began = second;
        visible = true;
        slide.play();
    }
    Label {
        id: caption
        textStyle.fontSize: FontSize.Medium
        textStyle.fontWeight: FontWeight.Bold
        textStyle.color: Color.White
        multiline: false
    }
    animations: [
        TranslateTransition {
            id: slide
            fromX: lane.travel
            toX: -lane.travel
            duration: 7000
            easingCurve: StockCurve.Linear
            onEnded: lane.visible = false
        }
    ]
}
