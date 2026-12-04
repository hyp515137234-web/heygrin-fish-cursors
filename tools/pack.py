"""Build the user ZIP from verified outputs. The standalone EXE embeds the same files."""
from pathlib import Path as P
from zipfile import ZipFile,ZIP_DEFLATED,ZipInfo
import hashlib,json
roles=json.loads(P('docs/roles.json').read_text(encoding='utf8'))
def txt(s):return s.replace('\r\n','\n').replace('\n','\r\n').encode('utf-8-sig')
table=['系统顺序    设计编号    指针名称    静态文件    可选动态文件']
for i,r in enumerate(roles,1):
    k=r['key'];ani=k+'.ani' if k in ('AppStarting','Wait') else ''
    table.append(f"{i:02d}    {r['design']:02d}    {r['zh']}    {k}.cur    {ani}")
files={'Heygrin-Fish-Setup.exe':P('dist/Heygrin-Fish-Setup.exe').read_bytes(),
       'START-HERE.txt':txt(P('docs/install.txt').read_text(encoding='utf8')),
       'Mapping.txt':txt('\n'.join(table)+'\n'),'Preview.png':P('art/approved.png').read_bytes(),
       'Animation.gif':P('docs/motion.gif').read_bytes(),'LICENSE':P('LICENSE').read_bytes(),'NOTICE.md':P('NOTICE.md').read_bytes()}
for p in sorted(P('build/cursors').iterdir()):
    if p.suffix in ('.cur','.ani'):files['Cursors/'+p.name]=p.read_bytes()
assert len(files)==26
files['SHA256SUMS.txt']=''.join(hashlib.sha256(v).hexdigest()+'  '+k+'\r\n' for k,v in files.items()).encode()
out=P('dist/Heygrin-Fish-Windows-x64.zip')
with ZipFile(out,'w') as z:
    for k,v in files.items():
        item=ZipInfo('Heygrin-Fish/'+k,(2026,12,4,0,0,0));item.external_attr=(0o100755 if k.endswith('.exe') else 0o100644)<<16
        z.writestr(item,v,compress_type=ZIP_DEFLATED,compresslevel=9)
with ZipFile(out) as z:assert z.testzip() is None
print(out,hashlib.sha256(out.read_bytes()).hexdigest())
