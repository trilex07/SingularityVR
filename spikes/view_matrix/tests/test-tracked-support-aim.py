"""Compile actual producer dispatch + actual tracked consumer, CPU only."""
import argparse,json,pathlib,subprocess,hashlib
R=pathlib.Path(__file__).resolve().parents[3]
ap=argparse.ArgumentParser();ap.add_argument('--out',required=True,type=pathlib.Path)
ap.add_argument('--source',type=pathlib.Path,default=R/'spikes/view_matrix/d3d9.cpp')
ap.add_argument('--expect-exit',type=int,choices=[0,1],required=True);a=ap.parse_args()
a.out.mkdir(parents=True,exist_ok=True);s=a.source.read_text(encoding='utf-8')
def body(start):
 b=s.index('{',start);i=b+1;d=1
 while d:d+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[start:i]
helpers=[]
for name in ['TrackedSupportAimRequested','TrackedSupportAimOrientation','UpdateTrackedSupportAim']:
 marker='static bool '+name+'('
 starts=[i for i in range(len(s)) if s.startswith(marker,i)]
 defs=[i for i in starts if s.index('{',i)<s.index(';',i)]
 if defs:helpers.append(body(defs[0]))
caller=body(s.index('static bool ApplyDualActionC('))
(a.out/'production-caller.inc').write_text('\n'.join(helpers+[caller]),encoding='utf-8')
anchor=s.index('dualtmd::UseSupportAimVector(');start=s.rfind('if (',0,anchor)
producer=body(start)
(a.out/'production-support-update.inc').write_text('void UpdateSupportProducer(float yawRad,float pitchRad){\n'+producer+'\n}\n',encoding='utf-8')
exe=a.out/'support.exe'
subprocess.run(['cl','/nologo','/O2','/EHsc','/std:c++17','/I'+str(a.out.resolve()),str(R/'spikes/view_matrix/tests/test-tracked-support-aim.cpp'),'/Fe:'+str(exe),'/Fo:'+str(a.out/'support.obj')],check=True)
p=subprocess.run([str(exe)],text=True,capture_output=True);print(p.stdout,p.stderr,'exit',p.returncode)
(a.out/'result.json').write_text(json.dumps({'exit':p.returncode,'expected_exit':a.expect_exit,'stdout':p.stdout,'source':str(a.source),'caller_sha256':hashlib.sha256(caller.encode()).hexdigest(),'producer_sha256':hashlib.sha256(producer.encode()).hexdigest()},indent=2)+'\n',encoding='utf-8')
assert p.returncode==a.expect_exit
