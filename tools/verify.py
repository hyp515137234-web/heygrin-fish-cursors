"""Structural checks for every size, mask, hotspot, animation frame and PE resource."""
import json, struct, hashlib, pathlib, pefile
P=pathlib.Path
keys='Arrow Help AppStarting Wait Crosshair IBeam NWPen No SizeNS SizeWE SizeNWSE SizeNESW SizeAll UpArrow Hand Pin Person'.split()
roles=json.loads(P('docs/roles.json').read_text(encoding='utf8'))
assert [r['key'] for r in roles]==keys
assert sorted(r['design'] for r in roles)==list(range(1,18))
meta={r['key']:r for r in roles}
sizes=[32,40,48,56,64,72,80,96,128]
def u(fmt,buf,off=0):return struct.unpack_from('<'+fmt,buf,off)
def cur(buf,key,anim=False):
    dims=[32,48,64] if anim else sizes+[192,256]
    assert u('HHH',buf)==(0,2,len(dims))
    at=6+16*len(dims)
    for i,n in enumerate(dims):
        w,h,pal,res,x,y,length,offset=u('BBBBHHII',buf,6+16*i)
        assert (w or 256,h or 256,pal,res,offset)==(n,n,0,0,at)
        assert [x,y]==meta[key]['hotspots'][str(n)] and x<n and y<n
        stride=4*((n+31)//32)
        assert length==40+4*n*n+stride*n and u('IiiHHI',buf,at)==(40,n,2*n,1,32,0)
        start=at+40
        alpha=buf[start+3:start+4*n*n:4]
        assert min(alpha)==0 and max(alpha)==255
        mask=buf[start+4*n*n:at+length]
        for row in range(n):
            bits=int.from_bytes(mask[row*stride:(row+1)*stride],'big')>>(stride*8-n)
            expect=int(''.join('0' if a else '1' for a in alpha[row*n:(row+1)*n]),2)
            assert bits==expect
        if key=='Crosshair':assert alpha[(n-1-y)*n+x]==0
        else:
            assert any(alpha[(n-1-b)*n+a] for a in range(max(0,x-2),min(n,x+3)) for b in range(max(0,y-2),min(n,y+3))), (key,n,x,y)
        at+=length
    assert at==len(buf)
def chunks(data):
    at=0
    while at<len(data):
        tag,n=u('4sI',data,at);assert at+8+n<=len(data)
        yield tag,data[at+8:at+8+n];at+=8+n+n%2
    assert at==len(data)
def ani(data,key):
    (tag,riff),=chunks(data);assert tag==b'RIFF' and riff[:4]==b'ACON'
    parts=dict(chunks(riff[4:]));assert u('9I',parts[b'anih'])==(36,16,16,0,0,0,0,4,1)
    assert u('16I',parts[b'rate'])==(4,)*16
    assert parts[b'LIST'][:4]==b'fram'
    frames=list(chunks(parts[b'LIST'][4:]));assert len(frames)==16 and len({hashlib.sha256(b).digest() for t,b in frames})==16
    for tag,b in frames:assert tag==b'icon';cur(b,key,True)
exe=P('dist/Heygrin-Fish-Setup.exe')
pe=pefile.PE(str(exe))
assert pe.FILE_HEADER.Machine==0x8664 and pe.OPTIONAL_HEADER.Subsystem==2
def resources(t):
    result={}
    for entry in pe.DIRECTORY_ENTRY_RESOURCE.entries:
        if entry.id!=t:continue
        for item in entry.directory.entries:
            d=item.directory.entries[0].data.struct
            result[item.id]=pe.get_data(d.OffsetToData,d.Size)
    return result
assert b'asInvoker' in resources(24)[1]
assert '安装动态版'.encode('utf-16le') in resources(5)[100]
files=[k+'.cur' for k in keys]+['AppStarting.ani','Wait.ani']
embedded=resources(10);assert len(embedded)==len(files)
for i,f in enumerate(files):
    buf=(P('build/cursors')/f).read_bytes()
    assert embedded[i+200]==buf
    (ani if f.endswith('ani') else cur)(buf,f.split('.')[0])
print('PASS: 17 roles, 17 CUR x 11 sizes, 2 ANI x 16 frames x 3 sizes, 283 bitmaps.')
print('PASS: DIB masks, frame timing, fixed hotspots, x64 GUI, asInvoker manifest, 19 embedded resources.')
print('Installer SHA256:',hashlib.sha256(exe.read_bytes()).hexdigest())
