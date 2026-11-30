#!/usr/bin/env python3
"""Build the launcher/layout helpers in an explicit, isolated output directory."""
import argparse,hashlib,json,os,subprocess
from pathlib import Path
import prepare_dosbox_icon as icon
import prepare_dosbox_changelog as changelog
from prepare_dosbox_about import build as about
from prepare_dosbox_disasm import prepare

R=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--output-dir',type=Path,required=True)
p.add_argument('--gallery',action='store_true')
p.add_argument('--probe',choices=['640x480','800x600','1024x768'])
a=p.parse_args();out=a.output_dir.resolve();rel=out.relative_to(R);out.mkdir(parents=True,exist_ok=True)
icon.OUT=out;icon.prepare();changelog.OUT=out/'changelog_text.h';changelog.build();about(out);prepare(out)
image=json.loads((R/'amiga/upstream.json').read_text())['image']
base=['podman','--connection',os.environ.get('ZZ_CLOCK_PODMAN_CONNECTION','podman-machine-default-root'),'run','--rm','--platform','linux/amd64','-v',str(R)+':/work','-w','/work',image,'m68k-amigaos-gcc','-std=c99','-noixemul','-m68020','-O2','-g','-Wall','-Wextra','-Werror','-Wno-unused-function','-Wno-misleading-indentation','-fwrapv','-Iamiga/dosbox/developer','-I'+str(rel)]
extra=[];name='ZZDosBox'
if a.gallery or a.probe:
 w,h=(a.probe or '1024x768').split('x')
 extra=['-DZZ_UI_LAYOUT_PROBE','-DZZ_UI_TEST_WIDTH='+w,'-DZZ_UI_TEST_HEIGHT='+h,'-DZZ_UI_CAPTURE_TICKS=1']
 if a.gallery:extra+=['-DZZ_UI_GALLERY']
 name='Gallery' if a.gallery else 'LayoutProbe'
commands=[]
def compile(sources,name,extra=None):
 cmd=base+(extra or [])+sources+['-lamiga','-o',str(rel/name)];commands.append(cmd);subprocess.run(cmd,cwd=R,check=True)
compile(['amiga/dosbox/launcher/main.c','amiga/dosbox/pc/cd_host.c',str(rel/'disasm.c')],name,extra)
if not (a.gallery or a.probe):
 for src,target in [('installer/organize.c','ZZOrganize'),('launcher/disk.c','ZZDosDisk'),('launcher/icon.c','MakeLauncherIcon'),('installer/doc_icons.c','DocIcons')]:compile(['amiga/dosbox/'+src],target)
 src='.context/amipkg-installer/client-src/src/core'
 compile(['amiga/dosbox/installer/main.c',src+'/averify.c','.context/amipkg-installer/tweetnacl.o'],'ZZInstall',['-I'+src])
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
files=[*sorted((R/'amiga/dosbox/launcher').glob('*')), *sorted((R/'amiga/dosbox/installer').glob('*')),R/'amiga/dosbox/version.h',R/'amiga/common/zzclock/mui.h',Path(__file__)]
(out/'build.json').write_text(json.dumps({'commands':commands,'sources':{str(f.relative_to(R)):sha(f) for f in files if f.is_file()},'outputs':{c[-1]:sha(R/c[-1]) for c in commands}},indent=2)+'\n')
