'use strict';
const fs = require('fs');
const path = require('path');
const vm = require('vm');
const assert = require('assert');
for (const layout of ['', 'passport']) {
    checkPlayer(fs.readFileSync(path.join(__dirname, '../native/assets', layout, 'VideoPage.qml'), 'utf8'));
}
require('./passport-keys-test');
require('./danmu-test');
require('./quality-test');

function checkPlayer(source) {
function body(marker) {
    const offset = source.indexOf(marker);
    assert(offset >= 0, 'Missing QML handler: ' + marker);
    const start = source.indexOf('{', offset);
    let depth = 1, end = start + 1;
    for (; depth && end < source.length; ++end) {
        if (source[end] === '{') ++depth;
        if (source[end] === '}') --depth;
    }
    assert.strictEqual(depth, 0);
    return source.slice(start + 1, end - 1);
}
const calls = [];
let stopped = 0;
const context = {
    discussion: {enabled:false}, pendingSeek: -1, seekPendingUntil: 0, scrubbing: false, syncingSlider: false, initializing: false,
    Date, Math, Number, playbackStatus: {text: ''}, bili: {stopSeekHold() { ++stopped; }},
    player: {
        position: 10000, duration: 120000, seekable: true,
        // BB10 SDK declares seek(track, position) and seekTime(position).
        seek() { throw new Error('Wrong API: seek requires track and position'); },
        seekTime(position) { assert.strictEqual(arguments.length, 1); calls.push(position); return 0; }
    }
};
context.detail = context;
vm.createContext(context);
const displayExpression = source.match(/property real displayPosition: ([^\r\n]+)/);
assert(displayExpression, 'Digit and slider must share a displayed position');
Object.defineProperty(context, 'displayPosition', {get() {return vm.runInContext(displayExpression[1], context);}});
context.syncTimeline = vm.runInContext('(function(){' + body('function syncTimeline()') + '})', context);
context.seekTo = vm.runInContext('(function(ms){' + body('function seekTo(ms)') + '})', context);
context.seekRelative = vm.runInContext('(function(ms){' + body('function seekRelative(ms)') + '})', context);
let slider = 0;
context.enabled = true;
const commit = vm.runInContext('(function(){' + body('onValueChanged:') + '})', context);
context.timeline = {};
Object.defineProperty(context.timeline, 'value', {get() {return slider;}, set(value) {slider=value;context.value=value;commit();}});
const update = vm.runInContext('(function(){' + body('onPositionChanged:') + '})', context);
context.syncTimeline();assert.strictEqual(slider,10000);assert.strictEqual(calls.length,0);
context.seekTo(60000);
assert.strictEqual(slider,60000);assert.strictEqual(context.displayPosition,60000);
context.seekRelative(15000);assert.strictEqual(slider,75000);
update();assert.strictEqual(slider,75000); // Old player position must not pull the thumb back.
context.seekRelative(15000);assert.strictEqual(slider,90000);
context.seekRelative(-15000);assert.strictEqual(slider,75000);
assert.strictEqual(slider,context.displayPosition);
assert.deepStrictEqual(calls, [60000, 75000, 90000, 75000]);
context.seekRelative(1000000);context.seekRelative(15000);
assert.deepStrictEqual(calls, [60000, 75000, 90000, 75000, 120000]);
context.seekRelative(-1000000);context.seekRelative(-15000);
assert.strictEqual(calls[calls.length - 1], 0);
const count = calls.length;
update();assert.strictEqual(context.pendingSeek, 0); // stale position ignored
context.player.position=0;update();assert.strictEqual(context.pendingSeek, -1);
context.player.position=1000;update();assert.strictEqual(slider, 1000);
assert.strictEqual(calls.length, count); // programmatic updates do not seek
context.scrubbing=true;slider=60000;
context.player.position=2000;update();assert.strictEqual(slider,60000); // Do not fight an active drag.
context.scrubbing=false;context.value=slider;commit();
assert.strictEqual(slider,60000);assert.strictEqual(context.displayPosition,60000);
assert.strictEqual(calls[calls.length-1],60000);
const afterDrag=calls.length;
context.player.position=60000;update();assert.strictEqual(slider,60000);
assert.strictEqual(context.pendingSeek,-1);assert.strictEqual(calls.length,afterDrag);
context.player.seekable=false;context.seekTo(50000);
assert.strictEqual(calls.length, afterDrag);assert.strictEqual(stopped, 1);
context.player.seekable=true;context.player.seekTime=()=>7;context.seekTo(50000);
assert.strictEqual(context.pendingSeek, -1);assert.strictEqual(stopped, 2);
assert.strictEqual(slider,60000);assert.strictEqual(slider,context.displayPosition);
assert(context.playbackStatus.text.includes('7'));
console.log('PASS keyboard thumb/digit alignment, cumulative targets, delayed confirmation, drag handoff, error rollback, bounds and feedback suppression');
}
