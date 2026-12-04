"""Run from repo root after npm run assets. Uses Zig 0.13.0."""
import subprocess,sys,os,pathlib
zig=os.environ.get('ZIG')
if not zig:
    try:
        import ziglang
        zig=str(pathlib.Path(ziglang.__file__).parent/('zig.exe' if os.name=='nt' else 'zig'))
    except ImportError:
        zig='zig'
def run(*args):subprocess.run([zig,*args],check=True)
pathlib.Path('dist').mkdir(exist_ok=True)
run('rc','/fo','build/app.res','app.rc')
base=['cc','-target','x86_64-windows-gnu','-Os','-s','-Wall','-Wextra','-Werror']
libs=['build/app.res','-ladvapi32','-luser32','-lshell32','-lgdi32']
run(*base,'-municode','-Wl,--subsystem,windows','src/main.c',*libs,'-o','dist/Heygrin-Fish-Setup.exe')
if '--tests' in sys.argv:run(*base,'tools/integration.c',*libs,'-o','build/integration.exe')
