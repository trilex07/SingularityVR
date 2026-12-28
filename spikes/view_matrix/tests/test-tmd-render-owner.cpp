// CPU observation of actual routing, not an oracle for unknown native ownership.
#define NOMINMAX
#include <windows.h>
#include <cstdio>
#include <initializer_list>
#include "../dual_weapon_tmd_policy.h"
#include "../tmd_attachment_identity.h"
#include "../weapon_reload_runtime.h"
#include "../vr_scene_mode.h"
#include "../tmd_gravity_decal.h"
template<class T>T Rd(const T& v){return v;}
LONG g_hideMeshIdx=3,g_fgRideAll=1,g_weaponHolstered=0,g_armsVerts=7444;
LONG g_inForeground=1,g_fgDrawCount=18,g_fgRideBailed=0,g_fgRideBailCount=0;
LONG g_weaponObj=0x123400,g_tmdOnOffHand=1,g_gunVerts=11387,g_fgRodeDraws=0;
LONG g_handsStatus=2,g_offHandValid=1,g_rtIsScene=1,g_fgPassConfirmed=1;
LONG g_frameDrawIdx=3330,g_fgWindowRejects=0;
const LONG kFgRideMax=64,kFgSanePass=64;unsigned g_fgPrimeWindow=8;
bool g_showControllerArms=false;int g_independentHands=1;
struct {bool shadow=false;}g_boundShaderLayout;
constexpr int HANDS_TMD=1,ARMED_NO=0;
bool context=true,animated=false,g_tmdHolsterWrist=true;
int PlayerArmed(){return 1;}
bool NativeAnimatedHandsNow(){return animated;}
bool FgIsExtraArm(UINT v){return v==390;}
bool FgMatchesSignature(UINT v){return v==9||v==7444;}
bool DualWeaponTmdContext(){return context;}
bool TmdRaised(){return g_handsStatus==HANDS_TMD;}
void RodeLearn(UINT){}template<class...A>void Log(const char*,A...){}
struct OwnerBuffer {unsigned releases=0;void Release(){++releases;}};
struct OwnerDevice {OwnerBuffer* bound=nullptr;HRESULT hr=S_OK;unsigned reads=0;
 HRESULT GetIndices(OwnerBuffer** out){++reads;*out=bound;return hr;}};
namespace hipknife {template<class T>void Release(T*& p){if(p)p->Release();p=nullptr;}}
bool g_tmdValkyrieAttachmentOwnerFix=false,g_nextIBVerified[3]={true,false,false};
OwnerBuffer nativeBuffer,otherBuffer;OwnerBuffer* g_nextIB[3]={&nativeBuffer,nullptr,nullptr};
bool g_handPoseValid[2]={true,true},g_handPositionValid[2]={true,true};int AimHand(){return 1;}
// The four-vertex world depth quad has its own fixture; it never matches these draws.
bool g_tmdWorldPrimeFix=true;bool IsTmdWorldDepthQuad(OwnerDevice*){return false;}
#define IDirect3DDevice9 OwnerDevice
#define IDirect3DIndexBuffer9 OwnerBuffer
#include "production-render-owner.inc"
#undef IDirect3DDevice9
#undef IDirect3DIndexBuffer9
#include "captured-owner-cases.inc"
static unsigned checks=0,failures=0;
static void Check(bool x,const char* label){++checks;if(!x){++failures;printf("FAIL %s\n",label);}}
int main(){
 for(const auto& c:captured){
  g_fgDrawCount=c.fg;g_frameDrawIdx=c.draw;
  Check(FgMatchWindow(),"captured confirmed scene/foreground context admitted");
  Check(!tmdattachment::Candidate(c.vertices,c.faces),"captured draw lacks existing cooked socket identity");
  const LONG weapon=g_weaponObj;
  g_handsStatus=2;const int before=RideTargetFor(c.vertices,0,c.faces);
  g_handsStatus=1;const int during=RideTargetFor(c.vertices,0,c.faces);
  // Releasing an input is not a native HANDS transition: no button is read here.
  const int released=RideTargetFor(c.vertices,0,c.faces);
  g_handsStatus=2;const int after=RideTargetFor(c.vertices,0,c.faces);
  Check(before==1&&during==2&&released==2&&after==1,"actual HANDS-only persistent right-left-right route");
  Check(g_weaponObj==weapon,"route never swaps native weapon identity");
  printf("captured seq=%u group=%u fg=%ld vertices=%u faces=%u route=%d/%d/%d/%d\n",
   c.sequence,c.group,c.fg,c.vertices,c.faces,before,during,released,after);
 }
 g_handsStatus=1;g_fgDrawCount=18;g_frameDrawIdx=3330;
 Check(RideTargetFor(7444,0,4402)==0,"known native TMD section has independent palette ownership");
 g_offHandValid=0;Check(RideTargetFor(9,0,8)==1,"lost offhand retains existing primary fallback");g_offHandValid=1;
 animated=true;Check(RideTargetFor(9,0,8)==0,"native animation retains ownership");animated=false;
 g_fgDrawCount=65;Check(RideTargetFor(9,0,8)==0,"existing pass budget prevents ride");g_fgDrawCount=18;
 g_fgRideAll=0;Check(RideTargetFor(9,0,8)==0,"ride option OFF unchanged");g_fgRideAll=1;
 g_hideMeshIdx=2;Check(RideTargetFor(9,0,8)==0,"hide-only mode never moves");g_hideMeshIdx=3;
 g_inForeground=0;g_frameDrawIdx=100;Check(RideTargetFor(9,0,8)==0,"outside foreground/prime window stays native");
 g_inForeground=1;g_fgPassConfirmed=1;g_handsStatus=1;
 // 390 stands for a socket part in an extra-arm role.
 g_weaponHolstered=1;g_handsStatus=1;
 Check(RideTargetFor(390,0,8)==2,"stored gun: raised TMD part follows the off hand");
 Check(RideTargetFor(7444,0,4402)==0,"stored gun: native TMD section keeps palette ownership");
 g_offHandValid=0;Check(RideTargetFor(390,0,8)==0,"stored gun: lost off hand keeps the native path");g_offHandValid=1;
 g_tmdHolsterWrist=false;Check(RideTargetFor(390,0,8)==0,"stored gun: option OFF keeps the native path");g_tmdHolsterWrist=true;
 g_handsStatus=2;Check(RideTargetFor(390,0,8)==0,"stored gun: arm roles stay native without the TMD");
 g_weaponHolstered=0;
 g_handsStatus=1;
 OwnerDevice dev;dev.bound=&nativeBuffer;
 auto route=[&](int ride=2,D3DPRIMITIVETYPE type=D3DPT_TRIANGLELIST,INT base=0,
  UINT min=11378,UINT vertices=9,UINT first=38502,UINT triangles=8){
  return TmdValkyrieAttachmentRide(&dev,ride,type,base,min,vertices,first,triangles);};
 Check(weaponreload::DrawPart(weaponreload::Kind::Valkyrie,0,11378,9,38502,8)==weaponreload::Part::Attachment,"actual native classifier owns captured range");
 Check(route()==2&&dev.reads==0,"default OFF preserves route without device reads");
 g_tmdValkyrieAttachmentOwnerFix=true;
 Check(route()==1&&nativeBuffer.releases==1,"verified native attachment stays right with balanced COM reference");
 for(const auto& c:captured){
  const LONG weapon=g_weaponObj;g_fgDrawCount=c.fg;g_frameDrawIdx=c.draw;
  g_handsStatus=2;Check(ReplayDraw(&dev,D3DPT_TRIANGLELIST,0,11378,9,38502,8)==1,"before TMD right attachment");
  g_handsStatus=1;Check(ReplayDraw(&dev,D3DPT_TRIANGLELIST,0,11378,9,38502,8)==1,"TMD raised right attachment");
  Check(ReplayDraw(&dev,D3DPT_TRIANGLELIST,0,11378,9,38502,8)==1,"released TMD button without HANDS transition retains right owner");
  g_handsStatus=2;Check(ReplayDraw(&dev,D3DPT_TRIANGLELIST,0,11378,9,38502,8)==1,"firearm HANDS transition retains same owner");
  Check(g_weaponObj==weapon,"no weapon swap");
 }
 g_handsStatus=1;
 for(int ride: {0,1,3})Check(route(ride)==ride,"other owners unchanged");
 Check(route(2,D3DPT_LINELIST)==2,"primitive type exact");
 for(int delta: {-1,1}){
  Check(route(2,D3DPT_TRIANGLELIST,delta)==2,"base exact");
  Check(route(2,D3DPT_TRIANGLELIST,0,11378+delta)==2,"min exact");
  Check(route(2,D3DPT_TRIANGLELIST,0,11378,9+delta)==2,"vertices exact");
  Check(route(2,D3DPT_TRIANGLELIST,0,11378,9,38502+delta)==2,"first exact");
  Check(route(2,D3DPT_TRIANGLELIST,0,11378,9,38502,8+delta)==2,"triangles exact");
 }
 g_gunVerts=8297;Check(route()==2,"other native weapon refused");g_gunVerts=11387;
 g_weaponObj=0;Check(route()==2,"missing native identity");g_weaponObj=0x123400;
 context=false;Check(route()==2,"native context owns readiness/menu/cinema gate");context=true;
 animated=true;Check(route()==2,"animated hands remain native");animated=false;
 g_weaponHolstered=1;Check(route()==2,"holstered unchanged");g_weaponHolstered=0;
 g_handsStatus=2;Check(route()==2,"only TMD native presentation");g_handsStatus=1;
 g_rtIsScene=0;Check(route()==2,"world target gate");g_rtIsScene=1;
 g_boundShaderLayout.shadow=true;Check(route()==2,"shadow unchanged");g_boundShaderLayout.shadow=false;
 g_fgPassConfirmed=0;g_fgDrawCount=18;Check(route()==2,"unconfirmed foreground refused");g_fgPassConfirmed=1;
 g_handPoseValid[1]=false;Check(route()==2,"primary pose required");g_handPoseValid[1]=true;
 g_handPositionValid[1]=false;Check(route()==2,"primary position required");g_handPositionValid[1]=true;
 g_nextIBVerified[0]=false;Check(route()==2,"unaudited IB refused");g_nextIBVerified[0]=true;
 g_nextIB[0]=nullptr;Check(route()==2,"missing IB refused");g_nextIB[0]=&nativeBuffer;
 dev.bound=&otherBuffer;Check(route()==2&&otherBuffer.releases==1,"same tuple on different IB refused and released");
 dev.bound=nullptr;Check(route()==2,"null bound IB refused");
 dev.bound=&nativeBuffer;dev.hr=E_FAIL;const auto releases=nativeBuffer.releases;
 Check(route()==2&&nativeBuffer.releases==releases+1,"failed device query preserves ownership and releases returned reference");
 Check(TmdValkyrieAttachmentRide(nullptr,2,D3DPT_TRIANGLELIST,0,11378,9,38502,8)==2,"missing device refused");
 printf("actual render-owner checks=%u failures=%u; pixel/headset result NOTRUN\n",checks,failures);
 return failures?1:0;
}
