const fs = require('fs');
const assert = require('assert');
const qml = fs.readFileSync(__dirname + '/../native/assets/passport/PassportKeys.qml', 'utf8');
const actions = [];
const state = {held: '', editing: false, action: k => actions.push(k),
               bili: {showKeys: () => actions.push('help')}};
function dispatch(name, unicode) {
    const block = qml.split('onKey' + name + ': {')[1].split('\n    }')[0];
    Function('event','scope','with(scope){' + block + '}')({unicode}, state);
}
function press(k) { dispatch('Pressed', k); }
function release(k) { dispatch('Released', k); }
press('M'); press('m'); release('m');
press(' '); press(' '); release(' ');
press('z'); press('z'); release('z');
assert.deepStrictEqual(actions, ['m',' ','help']);
state.editing = true;
for (const k of 'whfdlpmrz ') { press(k); release(k); }
press('\x1b'); release('\x1b');
assert.deepStrictEqual(actions, ['m',' ','help','escape']);
console.log('PASS repeat suppression, space, help, editing isolation, Escape');
