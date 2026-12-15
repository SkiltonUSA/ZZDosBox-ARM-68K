#!/usr/bin/env python3
"""Upgrade recorded AmiPkg editions to the organised launcher layout.

Retains hash-verified player binaries from each signed base installer.
Build helpers first with build_dosbox_layout.py; signing keys remain external.
"""
import argparse,sys,json,hashlib,subprocess,re,copy
from pathlib import Path
import refresh_amipkg_release as m
r=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--base-installer',type=Path,action='append',required=True)
p.add_argument('--build-dir',type=Path,required=True)
p.add_argument('--output-dir',type=Path,required=True)
p.add_argument('--signing-key',type=Path,required=True)
p.add_argument('--signer',type=Path,required=True)
p.add_argument('--lha',type=Path,required=True)
a=p.parse_args();out=a.output_dir.resolve();out.mkdir(parents=True,exist_ok=True)
bin=a.build_dir.resolve()
version=re.search(r'#define ZZ_DOSBOX_VERSION "([^" ]+)',(r/'amiga/dosbox/version.h').read_text()).group(1)
sha=lambda b:hashlib.sha256(b).hexdigest()
editions={}
for base in sorted(a.base_installer):
 edition='demos' if '-demos-' in base.name else 'standard';stage=out/('spec-'+edition);stage.mkdir(exist_ok=True)
 outer=m.read_lha(base.read_bytes());cp=next(n for n in outer if n.endswith('/Repository/packages.json'));folder=cp.rsplit('/Repository/',1)[0];cat=json.loads(outer[cp]);moves={};changes={};recipes={};retained={}
 for pkg in cat['packages']:
  ident=pkg['id'];members=m.read_lha(outer[folder+'/Repository/'+pkg['archive']['url'].rsplit('/',1)[-1]])
  moves[ident]={};changes[ident]={}
  if ident=='zzdosbox':
   if 'Core/PC/ZZDosBox-Launcher' not in members:raise ValueError('Use a pre-layout base installer; later updates use refresh_amipkg_release.py')
   for old,b in members.items():
    if not old.startswith('Core/'):continue
    rel=old[5:]
    if rel=='PC/ZZDosBox-Launcher':new=None
    elif rel=='PC/ZZDosBox-Launcher.info':new='ZZDosBox.info'
    elif rel.startswith('PC/'):
     n=rel[3:];new=('PackageManager/' if n=='MakeLauncherIcon' else 'Licenses/' if n.startswith('LICENSE') else 'Docs/' if n.endswith(('.md','.guide','.txt')) else 'Runtime/')+n
    elif rel=='LICENSE':new='licence.txt'
    elif rel=='ReadMe.txt':new='readme.txt'
    elif rel=='ZZInstall':new='PackageManager/ZZInstall'
    elif '/' not in rel:new='Docs/'+rel
    elif rel.startswith('docs/'):new='Docs/'+rel[5:]
    else:new=rel
    target='Core/'+new if new else None
    if target!=old:moves[ident][old]=target
    if b[:4]==bytes.fromhex('000003f3') and rel.startswith('PC/ZZDosBox') and rel!='PC/ZZDosBox-Launcher':retained[target]=sha(b)
   updates={'Core/ZZDosBox':(bin/'ZZDosBox').read_bytes(),
    'Core/Runtime/ZZDosDisk':(bin/'ZZDosDisk').read_bytes(),
    'Core/PackageManager/ZZInstall':(bin/'ZZInstall').read_bytes(),
    'Core/PackageManager/ZZOrganize':(bin/'ZZOrganize').read_bytes(),
    'Core/PackageManager/MakeLauncherIcon':(bin/'MakeLauncherIcon').read_bytes(),
    'Core/PackageManager/DocIcons':(bin/'DocIcons').read_bytes(),
    'Core/Docs/Changelog.md':(r/'amiga/dosbox/CHANGELOG.md').read_bytes(),
    'Core/Docs/Release-notes.md':(r/'docs/release-notes.md').read_bytes(),
    'Core/Docs/installation-layout.md':(r/'docs/installation-layout.md').read_bytes(),
    'Core/Docs/amipkg-installers.md':(r/'docs/amipkg-installers.md').read_bytes(),
    'Core/Docs/amiga-dosbox-launcher-navigation.md':(r/'docs/amiga-dosbox-launcher-navigation.md').read_bytes()}
   for n,b in m.distribution_documents(r).items():updates['Core/'+('Docs/' if n=='about.txt' else '')+n]=b
   updates['Core/Docs/README.md']=(r/'README.md').read_bytes()
   build={'application_version':version+' Beta','package_version':version+'-beta','launcher_sha256':sha(updates['Core/ZZDosBox']),'retained_executables':retained,'layout':'2; root launcher, Config and Runtime separated','base_installer_sha256':sha(base.read_bytes())}
   updates['Core/Docs/Release-builds.json']=(json.dumps(build,indent=2)+'\n').encode()
   recipes[ident]={'recipeSchema':2,'ops':[
    {'op':'preScript','lines':['FailAt 5','Stack 262144','ZZPKG:cache/extract/Core/PackageManager/ZZInstall check standard','ZZPKG:cache/extract/Core/PackageManager/ZZOrganize ZZDOSDEST:']},
    {'op':'copyTree','src':'Core','dest':'ZZDOSDEST:'},
    {'op':'postScript','lines':['FailAt 5','Stack 262144','ZZDOSDEST:PackageManager/ZZInstall seed standard ZZDOSDEST:','ZZDOSDEST:PackageManager/MakeLauncherIcon ZZDOSDEST:ZZDosBox','ZZDOSDEST:PackageManager/DocIcons ZZDOSDEST:']}]}
  else:
   updates={'Demos/ZZInstall':(bin/'ZZInstall').read_bytes()}
   recipe=copy.deepcopy(pkg['recipe'])
   for op in recipe['ops']:
    if op['op']=='copyTree':op['dest']='ZZDOSDEST:PackageManager/DemoDefaults'
    if 'lines' in op:op['lines']=[x.replace('ZZDOSDEST:ZZInstall','ZZDOSDEST:PackageManager/ZZInstall').replace('FailAt 10','FailAt 5') for x in op['lines']]
   recipes[ident]=recipe
  for n,b in updates.items():
   f=stage/ident/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(b);changes[ident][n]={'source':str(f),'sha256':sha(b)}
 installer={}
 script=outer[folder+'/Install'].decode().replace('ZZDOSDEST:ZZInstall','ZZDOSDEST:PackageManager/ZZInstall').replace('Open PC/ZZDosBox-Launcher','Open ZZDosBox')
 for n,b in {'Install':script.encode(),'Tools/ZZInstall':(bin/'ZZInstall').read_bytes(),'Installer-guide.md':(r/'docs/installation-layout.md').read_bytes()}.items():
  f=stage/'outer'/n;f.parent.mkdir(parents=True,exist_ok=True);f.write_bytes(b);installer[n]={'source':str(f),'sha256':sha(b)}
 spec={'base':str(base),'base_sha256':sha(base.read_bytes()),'version':version+'-beta','installer_folder':f'ZZDosBox-{version}-{edition}','relocations':moves,'changes':changes,'recipes':recipes,'installer_changes':installer,'notes':str(r/'docs/release-notes.md')}
 if edition=='demos':
  assert 'zzdosbox-demos' in changes
  spec['demo_defaults_sha256']=sha(m.demo_defaults())
 f=stage/'spec.json';f.write_text(json.dumps(spec,indent=2)+'\n')
 common={k:v for k,v in build.items() if k!='base_installer_sha256'}
 if editions and any(record[k]!=v for k,v in common.items()):
  raise ValueError('Editions have different launcher or player builds')
 editions[edition]={'base_installer_sha256':spec['base_sha256']}
 if edition=='demos':editions[edition]['demo_defaults_sha256']=spec['demo_defaults_sha256']
 record={**common,'editions':editions,'release_tag':'v'+version+'-beta','launcher_member':'Core/ZZDosBox','readme_member':'Core/readme.txt'}
 (r/'docs/installer-refresh-inputs.json').write_text(json.dumps(record,indent=2)+'\n')
 dest=out/f'ZZDosBox-{version}-beta-{edition}-amipkg.lha'
 m.refresh(spec,a.signing_key.resolve(),a.signer.resolve(),a.lha.resolve(),dest)
 subprocess.run([sys.executable,str(r/'scripts/check_release_docs.py'),'--launcher',str(bin/'ZZDosBox'),'--installer',str(dest)],check=True)
