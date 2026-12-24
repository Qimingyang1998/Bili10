const assert = require('assert');
const fs = require('fs');
const vm = require('vm');
const source = fs.readFileSync(__dirname + '/../native/assets/passport/VideoPage.qml','utf8');
const update = source.slice(source.indexOf('function updateQuality'), source.indexOf('property bool showDescription'));
const options = [];
const model = {
    quality: {removeAll(){options.length=0;}, add(item){options.push(item);}},
    optionDefinition: {createObject(){return {};}},
    playbackStatus: {text:''}, adjustingQuality:false
};
vm.runInNewContext(update,model);
model.updateQuality(80,64,[{quality:64,new_description:'720P 准高清'},{quality:16}],[64,16]);
assert.strictEqual(options[model.quality.selectedIndex].text,'720P');
assert(model.playbackStatus.text.includes('720P'));
assert.deepStrictEqual(options.map(o=>o.value),[16,32,64,80]);
model.updateQuality(80,80,[{quality:99,new_description:'1440P'},{quality:120,display_desc:'4K'}],[120,80]);
assert.strictEqual(options[model.quality.selectedIndex].text,'1080P');
assert.deepStrictEqual(options.slice(4).map(o=>o.text),['1440P','2160P']);
model.updateQuality(120,120,[],[120,80]);
assert.strictEqual(options[model.quality.selectedIndex].text,'2160P');
assert.strictEqual(model.adjustingQuality,false);
console.log('PASS quality selection, fallback, optional formats, reset');
