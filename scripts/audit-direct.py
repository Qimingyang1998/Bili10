"""Audit the actual new BAR; never relabel the old gateway executable."""
import base64
import hashlib
import json
import pathlib
import re
import struct
import zipfile

project = pathlib.Path(__file__).resolve().parent.parent
bar = project / 'outputs/Bili10-0.7.0-direct.bar'
if not bar.is_file():
    raise SystemExit('New standalone BAR is not built yet. The old 0.1.0 gateway BAR is not a substitute.')
with zipfile.ZipFile(bar) as archive:
    assert archive.testzip() is None, 'Damaged ZIP entry'
    manifest = archive.read('META-INF/MANIFEST.MF').decode('utf-8').replace('\r\n', '\n')
    assert re.search(r'^Package-Name: org\.bili10\.q10$', manifest, re.M)
    assert re.search(r'^Package-Version: 0\.7\.0\.11$', manifest, re.M)
    for section in manifest.split('\n\n'):
        name = re.search(r'^Archive-Asset-Name: (.+)$', section, re.M)
        digest = re.search(r'^Archive-Asset-SHA-512-Digest: (.+)$', section, re.M)
        if name:
            assert digest, 'Missing asset digest'
            actual = base64.urlsafe_b64encode(hashlib.sha512(archive.read(name[1])).digest()).decode().rstrip('=')
            assert actual == digest[1], 'Asset digest mismatch: ' + name[1]
    elf = archive.read('native/bili10')
    assert elf[:5] == b'\x7fELF\x01' and struct.unpack_from('<H', elf, 18)[0] == 40
    assert b'api.bilibili.com' in elf, 'Direct API host missing from executable'
    assert b'account.bilibili.com' in elf, 'Current QR login origin missing'
    assert b'/x/passport-login/web/qrcode/generate' in elf, 'QR login endpoint missing'
    for name in ['native/assets/main.qml','native/assets/VideoPage.qml','native/assets/AccountPage.qml']:
        content = archive.read(name)
        assert b'169.254.' not in content and b':8810' not in content
        assert '网关地址'.encode() not in content
    for page in ['main','AccountPage','AccountTile','IconTap','KeyGuide','PassportKeys','VideoPage','CommentPanel','BulletLane']:
        assert archive.read('native/assets/passport/' + page + '.qml'), 'Missing Passport page: ' + page
    assert b'TabbedPane {' in archive.read('native/assets/passport/main.qml')
    assert b'CommentPanel {' in archive.read('native/assets/passport/VideoPage.qml')
    assert b'/x/v1/dm/list.so' in elf and b'/x/v2/reply/wbi/main' in elf
    main = archive.read('native/assets/main.qml')
    assert b'videoPage' not in main and b'accountPage' not in main and b'createPage(' not in main, 'QML page-object cache regression'
    assert b'bili.openAccount()' in main and b'onClicked:' in main, 'Native account button missing'
    assert b'videoReady.connect' not in main, 'Video navigation must be owned by C++'
    assert 'bili10'.encode() not in main and b'TapHandler' not in main, 'Legacy custom navigation UI remains'
    assert b'dataModel: bili.videosModel' in main and b'videoModel.clear' not in main, 'Native incremental model missing'
    assert b'bili.more()' in main and b'bili.hasMore' in main, 'Native pagination missing'
    video = archive.read('native/assets/VideoPage.qml')
    assert b'Slider {' in video, 'Seek slider missing'
    assert b'player.videoDimensions.width' in video and b'player.videoDimensions.height' in video, 'Source aspect ratio missing'
    assert b'preferredHeight: preferredWidth / detail.videoAspect' in video, 'Fitted playback surface missing'
    assert b'commitSeek' not in video and b'if (!detail.syncingSlider && enabled) detail.seekTo(value)' in video, 'Committed slider seek missing'
    assert b'player.seekTime(target)' in video and b'player.seek(' not in video, 'Wrong BB10 seek API'
    assert b'property real displayPosition:' in video and b'detail.displayPosition' in video and b'function syncTimeline()' in video, 'Shared progress display missing'
    assert b'AsyncPlayer {' in video and b'player.stop()' not in video, 'Blocking QML playback path remains'
    assert b'PlaybackWorker' in elf and b'AsyncPlayer' in elf, 'Native async playback backend missing'
    assert b'bili.seekStep.connect' in video and b'seekRelative' in video, 'Keyboard seek binding missing'
    assert b'videoKeyEvent' in elf and b'keyLongReleased' in elf and b'SeekRepeater' in elf, 'Native held-key handler missing'
    assert b'Accept-Ranges: bytes' in elf and b'Content-Range: bytes' in elf, 'Range playback transport missing'
    assert b'/x/web-interface/wbi/index/top/feed/rcmd' in elf, 'Account recommendation endpoint missing'
    assert b'recommendationMatchesAccount' in elf, 'Recommendation account guard missing'
    assert b'bili.recommendations(false)' in main, 'Refresh recommendations control missing'
    ca = archive.read('native/assets/cacert.pem')
    assert hashlib.sha256(ca).hexdigest() == '427c064216761a1e72a8b30f0d954d08cb6e4435a82091fb865afd20c8497285'
    assert ca.count(b'-----BEGIN CERTIFICATE-----') == 118
report = {'bar':str(bar),'version':'0.7.0.11','size':bar.stat().st_size,'sha256':hashlib.sha256(bar.read_bytes()).hexdigest(),
          'elf':'ARM32','asset_digests':'passed','direct_api_host':True,'gateway_configuration':False,
          'native_navigation_contract':'passed','phone_https_verified':False,'phone_playback_verified':False}
(project / 'outputs/Bili10-0.7.0-direct-audit.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print(json.dumps(report,indent=2))
