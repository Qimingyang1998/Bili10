import bb.cascades 1.4

KeyListener {
    property bool editing: false
    property string held: ""
    signal action(string letter)
    onKeyPressed: {
        var k = (event.unicode || "").toLowerCase();
        if (event.key === 27 || k === "\u001b") k = "escape";
        if (!k || (editing && k !== "escape") || k === held) return;
        held = k;
        if (k !== "z" && k !== " ") action(k);
    }
    onKeyReleased: {
        var k = held;
        held = "";
        if (editing) return;
        if (k === "z") bili.showKeys();
        if (k === " ") action(k);
    }
    onKeyLongReleased: held = ""
}
