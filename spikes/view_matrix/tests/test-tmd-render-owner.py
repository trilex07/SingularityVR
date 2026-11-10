"""Replay archived draw context through exact production routing; no device/game."""
import argparse,hashlib,importlib.util,json,pathlib,subprocess
R=pathlib.Path(__file__).resolve().parents[3]
p=argparse.ArgumentParser();p.add_argument('--traces',type=pathlib.Path,required=True)
p.add_argument('--native-log',type=pathlib.Path,required=True);p.add_argument('--source',type=pathlib.Path);p.add_argument('--expect-failures',type=int,default=0);p.add_argument('--out',type=pathlib.Path,required=True);a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
spec=importlib.util.spec_from_file_location('trace',R/'tools/analyze-shadow-pass-trace.py')
trace=importlib.util.module_from_spec(spec);spec.loader.exec_module(trace)
s=(a.source or R/'spikes/view_matrix/d3d9.cpp').read_text(encoding='utf-8')
def body(marker):
 start=s.index(marker);i=s.index('{',start)+1;depth=1
 while depth:depth+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[start:i]
pieces=[body('inline bool FgMatchWindow() {'),body('static bool FgRidesGun(UINT verts) {'),body('static int RideTargetFor(UINT verts,UINT first,UINT triangles) {')]
if 'static int TmdValkyrieAttachmentRide(' in s:
 pieces.append(body('static int TmdValkyrieAttachmentRide('))
else:
 pieces.append('static int TmdValkyrieAttachmentRide(IDirect3DDevice9*,int ride,D3DPRIMITIVETYPE,INT,UINT,UINT,UINT,UINT){return ride;} // baseline compatibility only')
start=s.index('    int rideTo = isGun ? 1 : RideTargetFor(numVertices,startIndex,primCount);')
end=s.index('    if(!isGun && rideTo==2',start)
pieces.append('static int ReplayDraw(IDirect3DDevice9* dev,D3DPRIMITIVETYPE t,INT baseVertex,UINT minIndex,UINT numVertices,UINT startIndex,UINT primCount){const bool isGun=false;\n'+s[start:end]+'return rideTo;}')
(a.out/'production-render-owner.inc').write_text('\n'.join(pieces),encoding='utf-8')
# Native log contains legacy localized bytes; these producer records are ASCII.
# Latin-1 is lossless for matching only; hash the untouched original bytes below.
native=a.native_log.read_bytes().decode('latin-1')
needle='next reload draw gate: stage=1 kind=1 part=2 verts=9 prim=8 first=38502 min=11378 base=0 moved=2 fg=1 scene=1 paused=0 wheel=0 thread=1'
assert needle in native
assert 'next reload draw gate: stage=10 kind=1 part=1 verts=11387' in native
cases=[];evidence=[{'path':str(a.native_log.resolve()),'sha256':hashlib.sha256(a.native_log.read_bytes()).hexdigest().upper(),'actual_native_draw':needle}]
for seq,groups in [(2,[400,401]),(3,[462,463])]:
 file=a.traces/f'shadow-pass-54060-{seq}.txt';t=trace.read_trace(file)
 evidence.append({'path':str(file.resolve()),'sha256':hashlib.sha256(file.read_bytes()).hexdigest().upper()})
 for idx in groups:
  g=t['groups'][idx];events=[x for x in t['events'] if int(x['group'])==idx]
  assert len(events)==1 and g['geometry']['moved']=='2'
  assert int(g['verts'])==9 and g['prims']=='8..8' and int(events[0]['fgCount'])==18
  cases.append({'sequence':seq,'group':idx,'vertices':int(g['verts']),'faces':8,'fg':int(events[0]['fgCount']),'draw':int(events[0]['draw']),
   'geometry':g['geometry'],'VS_hash_setter_cached':g['VS_hash'],'PS_hash_setter_cached':g['PS_hash'],'pipeline':g['pipeline']})
header='struct Captured {unsigned sequence,group,vertices,faces;LONG fg,draw;};\nconstexpr Captured captured[]={\n'
header+=',\n'.join('{'+','.join(str(c[k]) for k in ['sequence','group','vertices','faces','fg','draw'])+'}' for c in cases)+'\n};\n'
(a.out/'captured-owner-cases.inc').write_text(header,encoding='utf-8')
exe=a.out/'owner.exe'
subprocess.run(['cl','/nologo','/O2','/EHsc','/std:c++17','/I'+str(a.out.resolve()),str(R/'spikes/view_matrix/tests/test-tmd-render-owner.cpp'),'/Fe:'+str(exe),'/Fo:'+str(a.out/'owner.obj')],check=True)
q=subprocess.run([str(exe)],capture_output=True,text=True);print(q.stdout);assert q.returncode==(1 if a.expect_failures else 0);assert ('failures='+str(a.expect_failures)) in q.stdout
result={'exit':q.returncode,'scope':'Actual production route and DIP dispatch; native attachment ownership from full logged range; pixels NOTRUN','stdout':q.stdout,'cases':cases,'evidence':evidence,
 'source_sha256':hashlib.sha256(s.encode()).hexdigest().upper(),'extracted_sha256':hashlib.sha256('\n'.join(pieces).encode()).hexdigest().upper(),
 'limitations':['Valkyrie attachment full DIP range separately logged; VB bytes/declaration not saved.','Shader identities are setter-cached, not device-query-verified.','No corrupt/cleared same-scene firearm pair; routing RED/GREEN is not pixel acceptance.']}
(a.out/'result.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
