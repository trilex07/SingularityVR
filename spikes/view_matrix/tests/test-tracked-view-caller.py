"""Extract actual caller and archived observed component/head pairs; CPU only.
Run in VS x86 shell. --source may point to an isolated baseline source copy.
No live log modification, native calls, renderer/device loading or input.
"""
import argparse
import hashlib
import json
import pathlib
import re
import subprocess

ROOT=pathlib.Path(__file__).resolve().parents[3]
ap=argparse.ArgumentParser()
ap.add_argument('--out',type=pathlib.Path,required=True)
ap.add_argument('--basis-log',type=pathlib.Path,required=True)
ap.add_argument('--source',type=pathlib.Path,default=ROOT/'spikes/view_matrix/d3d9.cpp')
ap.add_argument('--expect-exit',type=int,choices=[0,1],required=True)
args=ap.parse_args();args.out.mkdir(parents=True,exist_ok=True)
source=args.source.read_text(encoding='utf-8')
start=source.index('static bool ApplyDualActionC(');brace=source.index('{',start);end=brace+1;depth=1
while depth:
    depth+=(source[end]=='{')-(source[end]=='}');end+=1
body=source[start:end]
(args.out/'production-caller.inc').write_text(body,encoding='utf-8')
pattern=r'tracked-grip basis: .*?cameraUU=(-?\d+),(-?\d+).*?local=\[([^\]]+)\]'
samples=re.findall(pattern,args.basis_log.read_text(encoding='utf-8',errors='replace'))
assert len(samples)==3, len(samples)
data=''.join(f'{yaw} {pitch} '+mat.replace(',',' ').replace(';',' ')+'\n' for yaw,pitch,mat in samples)
(args.out/'observed.txt').write_text(data,encoding='utf-8')
exe=args.out/'caller.exe'
subprocess.run(['cl','/nologo','/O2','/EHsc','/std:c++17','/I'+str(args.out.resolve()),str(ROOT/'spikes/view_matrix/tests/test-tracked-view-caller.cpp'),'/Fe:'+str(exe),'/Fo:'+str(args.out/'caller.obj')],check=True)
run=subprocess.run([str(exe),str(args.out/'observed.txt')],text=True,capture_output=True)
print(run.stdout,run.stderr,'actual exit',run.returncode)
receipt={'actual_exit':run.returncode,'expected_exit':args.expect_exit,'stdout':run.stdout,'body_sha256':hashlib.sha256(body.encode()).hexdigest(),'source_path':str(args.source),'basis_log':str(args.basis_log),'samples':samples}
(args.out/'result.json').write_text(json.dumps(receipt,indent=2)+'\n',encoding='utf-8')
assert run.returncode==args.expect_exit
