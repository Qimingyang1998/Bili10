"""Check the live recommendation response without reading user credentials."""
import hashlib
import json
import pathlib
import re
import ssl
import time
import urllib.parse
import urllib.request

root = pathlib.Path(__file__).resolve().parent.parent
context = ssl.create_default_context(cafile=str(root / 'native/assets/cacert.pem'))
context.minimum_version = ssl.TLSVersion.TLSv1_2
context.maximum_version = ssl.TLSVersion.TLSv1_2
headers = {'User-Agent': 'Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36',
           'Referer': 'https://www.bilibili.com/', 'Accept-Encoding': 'identity'}

def request(path):
    with urllib.request.urlopen(urllib.request.Request('https://api.bilibili.com' + path, headers=headers), context=context, timeout=25) as response:
        return json.load(response)

nav = request('/x/web-interface/nav')
images = nav['data']['wbi_img']
raw = ''.join(pathlib.PurePosixPath(urllib.parse.urlsplit(images[k]).path).stem for k in ('img_url', 'sub_url'))
assert re.fullmatch('[a-fA-F0-9]{64}', raw)
order = [46,47,18,2,53,8,23,32,15,50,10,31,58,3,45,35,27,43,5,49,33,9,42,19,29,28,14,39,12,38,41,13]
key = ''.join(raw[i] for i in order)
report = {'credentials_used': False, 'authenticated_recommendations_verified': False, 'phone_verified': False, 'pages': []}
previous = ''
for index in (1, 2):
    args = {'fresh_idx': str(index), 'fresh_idx_1h': str(index), 'brush': str(index), 'ps': '12', 'fresh_type': '4',
            'feed_version': 'V8', 'homepage_ver': '1', 'web_location': '1430650', 'wts': str(int(time.time()))}
    if previous:
        args['last_showlist'] = previous
    query = urllib.parse.urlencode(sorted(args.items()), quote_via=urllib.parse.quote)
    query += '&w_rid=' + hashlib.md5((query + key).encode('utf-8')).hexdigest()
    result = request('/x/web-interface/wbi/index/top/feed/rcmd?' + query)
    assert result.get('code') == 0, 'Live recommendation interface returned an error'
    data = result['data']
    rows = data['item']
    assert isinstance(rows, list) and 'mid' in data
    assert int(data['mid'] or 0) == 0, 'Credential-free probe unexpectedly returned an account'
    organic = [v for v in rows if v.get('goto') == 'av' and re.fullmatch('BV[A-Za-z0-9]{10}', v.get('bvid', ''))
               and not v.get('is_ad') and not v.get('business_info') and not v.get('ad_info')]
    previous = ','.join('av_' + str(v['id']) for v in organic[-30:] if int(v.get('id', 0)) > 0)
    report['pages'].append({'fresh_idx': index, 'code': result['code'], 'returned_rows': len(rows),
                            'ordinary_video_rows': len(organic), 'account_mid_is_zero': True,
                            'client_must_reject_as_personalized': True})
(root / 'outputs/direct-0.6-recommendations-live.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
print(json.dumps(report, indent=2))
