#!/usr/bin/env python3
"""Exercise paged aliases and instruction-fetch faults in the ARM instruction model.
Requires a completed PC build and Unicorn. The normal paged-JIT guard is enforced.
No hardware deployment, commercial images, or production guard changes.
"""
import argparse, importlib.util, subprocess, json
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('build',type=Path);a=p.parse_args()
out=ROOT/'.context/amiga/dosbox-paging-cases';out.mkdir(parents=True,exist_ok=True)
spec=importlib.util.spec_from_file_location('check_pc',ROOT/'tests/amiga/dosbox/check_pc_arm.py')
m=importlib.util.module_from_spec(spec);spec.loader.exec_module(m);m.OUT=a.build.resolve()
build=json.loads((a.build/'build.json').read_text())
rates=(333333333,400000000) if build.get('build_options',{}).get('pc_runtime_clock') else (333333333,)
high='-DTEST_HIGH_BANK'
# Output name, assembly source, expected faults and optional fixture switches.
cases=[
 ('paging_alias','paging_alias',0),
 ('paging_fetch','paging_fetch',1),
 ('paging_rmw','paging_rmw',1),
 ('paging_nested','paging_nested',2),
 ('paging_alias_high','paging_alias',0,high),
 ('paging_fetch_high','paging_fetch',1,high),
 ('paging_rmw_high','paging_rmw',1,high),
 ('paging_abs32_high','paging_fetch',1,high,'-DTEST_ABS32'),
 ('paging_modrm_high','paging_fetch',1,high,'-DTEST_MODRM'),
]
if build.get('x87'):cases.append(('paging_x87_high','paging_alias',0,high,'-DTEST_X87'))
for name,source,faults,*defines in cases:
 obj=out/(name+'.o');binary=out/(name+'.bin')
 subprocess.run(['clang','--target=i386-none-elf',*defines,'-c',str(ROOT/'tests/amiga/dosbox'/(source+'.S')),'-o',str(obj)],check=True)
 subprocess.run(['/opt/homebrew/opt/lld/bin/ld.lld','-m','elf_i386','--image-base=0','-Ttext','0x7c00','--oformat=binary',str(obj),'-o',str(binary)],check=True)
 assert len(binary.read_bytes())==512
 for hz in rates:
  print(name,'synthetic timer Hz',hz,flush=True)
  m.run(0x12000040,'paging',options=(8,0,3000),paging_fixture=binary,paging_faults=faults,timer_hz=hz)
