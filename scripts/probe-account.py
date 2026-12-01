"""Check public QR endpoints without completing login or saving login secrets."""
import http.cookiejar
import json
import pathlib
import ssl
import urllib.parse
import urllib.request

root = pathlib.Path(__file__).resolve().parent.parent
context = ssl.create_default_context(cafile=str(root / 'native/assets/cacert.pem'))
context.minimum_version = context.maximum_version = ssl.TLSVersion.TLSv1_2
opener = urllib.request.build_opener(urllib.request.HTTPSHandler(context=context), urllib.request.HTTPCookieProcessor(http.cookiejar.CookieJar()))
opener.addheaders = [('User-Agent','Mozilla/5.0'),('Referer','https://www.bilibili.com/'),('Accept-Encoding','identity')]
with opener.open('https://passport.bilibili.com/x/passport-login/web/qrcode/generate',timeout=25) as response:
    result = json.load(response)
assert result['code'] == 0
url = urllib.parse.urlsplit(result['data']['url'])
assert url.scheme == 'https' and url.hostname in ('passport.bilibili.com','account.bilibili.com')
key = result['data']['qrcode_key']
with opener.open('https://passport.bilibili.com/x/passport-login/web/qrcode/poll?' + urllib.parse.urlencode({'qrcode_key':key}),timeout=25) as response:
    status = json.load(response)
assert status['code'] == 0 and status['data']['code'] == 86101
report = {'generation':'passed','qr_origin':url.hostname,'poll_state':86101,'tls':'1.2, bundled CA','user_login_completed':False,'secrets_saved':False}
(root/'outputs/account-upstream-check.json').write_text(json.dumps(report,indent=2),encoding='utf-8')
print(json.dumps(report,indent=2))
