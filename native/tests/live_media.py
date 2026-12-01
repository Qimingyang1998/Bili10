"""Optional live smoke check; configuration arrives on stdin, no signed URLs are logged."""
import http.client
import json
import subprocess
import sys
import tempfile
import urllib.parse

configuration=json.load(sys.stdin)
with tempfile.TemporaryDirectory() as cache:
    process=subprocess.Popen([sys.argv[1],configuration['url'],str(configuration['size']),configuration['bvid'],cache],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
    try:
        url=urllib.parse.urlsplit(process.stdout.readline().strip())
        assert url.hostname=='127.0.0.1'
        client=http.client.HTTPConnection(url.hostname,url.port,timeout=40)
        client.request('GET',url.path,headers={'Range':'bytes=0-31'})
        response=client.getresponse();data=response.read();assert response.status==206 and data[4:8]==b'ftyp'
        client.close()
        client=http.client.HTTPConnection(url.hostname,url.port,timeout=40)
        client.request('GET',url.path,headers={'Range':'bytes='+str(configuration['size']-32)+'-'})
        response=client.getresponse();tail=response.read();assert response.status==206 and len(tail)==32
        client.close()
        print(json.dumps({'bvid':configuration['bvid'],'range_head':206,'mp4_header':True,'range_tail':206,'tail_bytes':len(tail),'phone_decoder_verified':False}))
    finally:
        process.terminate();process.wait(timeout=5)
