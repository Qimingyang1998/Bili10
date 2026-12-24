const assert = require('assert');
const vm = require('vm');
const source = require('fs').readFileSync(__dirname+'/../native/assets/passport/VideoPage.qml','utf8');
const lane = () => ({
    began:-10, value:'',
    clearLine(){this.began=-10;this.value='';},
    launch(value,sec){this.began=sec;this.value=value;}
});
const s = {running:true,pendingSeek:-1,scrubbing:false,lastSecond:-1,
    player:{position:0},firstLane:lane(),secondLane:lane(),
    discussion:{enabled:true,bullet:t=>'text'+t}};
vm.runInNewContext(source.slice(source.indexOf('function resetLines'),source.indexOf('function commentsView')),s);
function at(ms){s.player.position=ms;s.tick();}
at(0);at(500);assert.strictEqual(s.secondLane.value,'');
at(1000);at(2000);
assert.strictEqual(s.firstLane.value,'text0');assert.strictEqual(s.secondLane.value,'text1');
at(18000);assert.strictEqual(s.firstLane.value,'text18');assert.strictEqual(s.secondLane.value,'');
s.pendingSeek=999;at(19000);assert.strictEqual(s.lastSecond,18);
s.pendingSeek=-1;at(1000);assert.strictEqual(s.firstLane.value,'text1');
s.running=false;at(3000);assert.strictEqual(s.lastSecond,1);
s.running=true;s.discussion.enabled=false;at(4500);assert.strictEqual(s.lastSecond,1);
console.log('PASS lanes, throttling, forward/back seeks, pending seeks, pause and disable');
