import http.client
import http.server
import pathlib
import re
import socket
import subprocess
import sys
import tempfile
import threading
import time
import urllib.parse

payload = (bytes(range(251))*9000)[:2*1024*1024+191]
requests = []
offline = False
class Origin(http.server.BaseHTTPRequestHandler):
    def log_message(self,*args): pass
    def do_GET(self):
        if offline: self.send_error(503); return
        match = re.fullmatch(r'bytes=(\d+)-(\d+)',self.headers.get('Range',''))
        if not match: self.send_error(400); return
        start,end = map(int,match.groups()); requests.append((start,end))
        self.send_response(206);self.send_header('Content-Type','video/mp4')
        self.send_header('Content-Range',f'bytes {start}-{end}/{len(payload)}')
        self.send_header('Content-Length',str(end-start+1));self.end_headers()
        try:self.wfile.write(payload[start:end+1])
        except (BrokenPipeError,ConnectionResetError):pass
class Server(http.server.ThreadingHTTPServer):
    daemon_threads=True
    def handle_error(self,*args):pass

origin=Server(('127.0.0.1',0),Origin)
threading.Thread(target=origin.serve_forever,daemon=True).start()
def launch(cache):
    process=subprocess.Popen([sys.argv[1],f'http://127.0.0.1:{origin.server_port}/video',str(len(payload)),'same-cid-quality',cache],stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True)
    url=process.stdout.readline().strip();assert url.startswith('http://127.0.0.1:'),url
    return process,urllib.parse.urlsplit(url)
def request(url,range_value=None,method='GET',path=None):
    client=http.client.HTTPConnection(url.hostname,url.port,timeout=10)
    headers={} if range_value is None else {'Range':range_value}
    client.request(method,path or url.path,headers=headers)
    response=client.getresponse();body=response.read();status=response.status;meta=dict(response.getheaders());client.close()
    return status,meta,body
with tempfile.TemporaryDirectory() as cache:
    process,url=launch(cache)
    try:
        status,headers,body=request(url,method='HEAD');assert status==200 and int(headers['Content-Length'])==len(payload) and body==b''
        assert not requests,'HEAD must not fetch the video'
        status,headers,body=request(url,'bytes=0-31');assert status==206 and body==payload[:32] and headers['Accept-Ranges']=='bytes'
        assert requests==[(0,1024*1024-1)]
        start=2*1024*1024+10
        status,headers,body=request(url,f'bytes={start}-');assert status==206 and body==payload[start:]
        status,headers,body=request(url,'bytes=1048579-2097160');assert body==payload[1048579:2097161]
        count=len(requests)
        status,headers,body=request(url);assert status==200 and body==payload
        assert len(requests)==count,'Completed blocks must be reused'
        assert request(url,'bytes=-17')[2]==payload[-17:]
        assert request(url,'bytes=0-999999999')[2]==payload
        for invalid in ['bytes=1-0','bytes=0-1,3-4','bytes=-0','bytes=999999999999999999999999-']:
            assert request(url,invalid)[0]==416
        assert request(url,path='/wrong-token')[0]==404
        assert request(url,method='POST')[0]==405
        for _ in range(20):
            client=socket.create_connection((url.hostname,url.port),timeout=3)
            client.sendall(f'GET {url.path} HTTP/1.1\r\nHost: localhost\r\nRange: bytes=0-31\r\n\r\n'.encode());client.close()
        assert request(url,'bytes=7-27')[2]==payload[7:28]
        assert process.poll() is None,'Cancellation must not crash the transport'
    finally:process.terminate();process.wait(timeout=5)
    offline=True
    process,url=launch(cache)
    try:
        count=len(requests)
        assert request(url,'bytes=0-31')[2]==payload[:32]
        assert len(requests)==count,'Cache must survive playback sessions'
    finally:process.terminate();process.wait(timeout=5)
offline=False
payload=(bytes(range(251))*140000)[:32*1024*1024]
requests.clear()
with tempfile.TemporaryDirectory() as cache:
    process,url=launch(cache)
    slow=socket.create_connection((url.hostname,url.port),timeout=3)
    slow.sendall(f'GET {url.path} HTTP/1.1\r\nHost: localhost\r\n\r\n'.encode())
    slow.recv(128);time.sleep(0.3)
    try:
        assert len(requests)<16,'A stalled player must not download the entire 32 MiB video'
        assert request(url,f'bytes={len(payload)-32}-')[2]==payload[-32:],'A stalled reader must not block seeking'
    finally:slow.close();process.terminate();process.wait(timeout=5)
with tempfile.TemporaryDirectory() as cache:
    for i in range(140):
        with open(pathlib.Path(cache)/f'old-{i}.blk','wb') as file:file.truncate(1024*1024)
    process,url=launch(cache)
    try:
        assert sum(p.stat().st_size for p in pathlib.Path(cache).glob('*.blk'))<=128*1024*1024,'Disk cache exceeds budget'
    finally:process.terminate();process.wait(timeout=5)
origin.shutdown()
print('PASS HEAD, ranges/seeking, persistent cache, access restrictions, cancellation, slow-reader backpressure, parallel seek and 128 MiB disk budget')
