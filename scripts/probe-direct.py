"""Read-only upstream checks. Host TLS success is not proof of Q10 TLS compatibility."""
import argparse
import concurrent.futures
import hashlib
import http.cookiejar
import json
import pathlib
import re
import ssl
import time
import urllib.parse
import urllib.request

parser = argparse.ArgumentParser()
parser.add_argument('--bvid', default='BV1xx411c7mD')
options = parser.parse_args()
assert re.fullmatch(r'BV[A-Za-z0-9]{10}', options.bvid)
project = pathlib.Path(__file__).resolve().parent.parent
context = ssl.create_default_context(cafile=str(project / 'native/assets/cacert.pem'))
context.minimum_version = ssl.TLSVersion.TLSv1_2
context.maximum_version = ssl.TLSVersion.TLSv1_2
jar = http.cookiejar.CookieJar()
opener = urllib.request.build_opener(urllib.request.HTTPSHandler(context=context), urllib.request.HTTPCookieProcessor(jar))
opener.addheaders = [('User-Agent', 'Mozilla/5.0 (X11; Linux x86_64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/120.0.0.0 Safari/537.36'), ('Referer', 'https://www.bilibili.com/'), ('Accept-Encoding', 'identity')]
report = {'phone_verified': False, 'host_protocol': 'TLS 1.2 only', 'checks': {}}

def api(path):
    with opener.open('https://api.bilibili.com' + path, timeout=25) as response:
        result = json.load(response)
    return result

def check(name, callback):
    try:
        value = callback()
        report['checks'][name] = value
        print(name + ': ' + json.dumps(value, ensure_ascii=False), flush=True)
        return value
    except Exception as exc:
        report['checks'][name] = {'error': str(exc)}
        print(name + ': ' + str(exc), flush=True)
        return None

nav = check('nav', lambda: api('/x/web-interface/nav'))
order = [46,47,18,2,53,8,23,32,15,50,10,31,58,3,45,35,27,43,5,49,33,9,42,19,29,28,14,39,12,38,41,13]
key = ''
if nav:
    keys = nav.get('data', {}).get('wbi_img', {})
    raw = ''.join(pathlib.PurePosixPath(urllib.parse.urlsplit(keys.get(k, '')).path).stem for k in ['img_url', 'sub_url'])
    if re.fullmatch('[a-fA-F0-9]{64}', raw):
        key = ''.join(raw[i] for i in order)

def signed(args):
    args = dict(args, wts=str(int(time.time())))
    query = urllib.parse.urlencode(sorted((k, re.sub(r"[!'()*]", '', str(v))) for k,v in args.items()), quote_via=urllib.parse.quote)
    return query + '&w_rid=' + hashlib.md5((query + key).encode()).hexdigest()

check('popular', lambda: {'code': (r := api('/x/web-interface/popular?ps=1&pn=1')).get('code'), 'items': len(r.get('data', {}).get('list', []))})
if key:
    check('search', lambda: {'code': (r := api('/x/web-interface/wbi/search/type?' + signed({'search_type':'video', 'keyword':'黑莓Q10', 'page':'1'}))).get('code'), 'items':len(r.get('data', {}).get('result', [])), 'message': r.get('message')})
detail = check('detail', lambda: api('/x/web-interface/view?bvid=' + options.bvid))
if key and detail and detail.get('code') == 0:
    cid = detail['data']['pages'][0]['cid']
    result = api('/x/player/wbi/playurl?' + signed({'bvid':options.bvid,'cid':str(cid),'qn':'16','fnval':'1','fnver':'0','platform':'html5','high_quality':'0'}))
    streams = result.get('data', {}).get('durl', [])
    check('playurl', lambda: {'code':result.get('code'), 'format':result.get('data',{}).get('format'), 'streams':len(streams), 'message':result.get('message')})
    if len(streams) == 1:
        url = streams[0]['url'].replace('http://', 'https://', 1)
        host = urllib.parse.urlsplit(url).hostname
        assert host.endswith(('.bilivideo.com','.bilivideo.cn','.hdslb.com'))
        def range_check():
            request = urllib.request.Request(url, headers={'Range':'bytes=0-31'})
            with opener.open(request, timeout=25) as response:
                data = response.read(32)
                return {'http':response.status,'type':response.headers.get('Content-Type'),'mp4_header':data[4:8] == b'ftyp'}
        check('media_range', range_check)
(project / 'outputs/direct-upstream-check.json').write_text(json.dumps(report,ensure_ascii=False,indent=2),encoding='utf-8')
