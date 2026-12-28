#include "../tracked_grip_wrist.h"
#include "../dual_weapon_tmd_policy.h"
using XrVector3f=gloves::V;
bool g_trackedSupportAim=true;
trackedgrip::SupportLine g_supportLine;bool g_tmdHolsterWrist=true;
bool g_handPositionValid[2]{true,true},g_handPoseValid[2]{true,true};
gloves::V g_handLastPos[2]{{.2f,1.3f,-.65f},{.2f,1.3f,-.35f}};
int32_t g_gunVerts=11387,g_weaponHolstered=0,g_handsStatus=1,g_gamePaused=0,g_vrUiMenu=0;
int32_t g_handDevYawUU=0,g_handDevPitchUU=0,g_handDevRollUU=0;
float g_headRollRad=0;int g_yawSign=1,g_pitchSign=1;
constexpr float kRadToUU=65536.f/6.2831853f;
bool context=true,animated=false;
bool DualWeaponTmdContext(){return context;}
bool NativeAnimatedHandsNow(){return animated;}
template<class T> T InterlockedExchange(T* dst,T value){T old=*dst;*dst=value;return old;}
#define main HeadFixtureMain
#define SUPPORT_PIPELINE_FIXTURE
#include "test-tracked-view-caller.cpp"
#undef main
#include "production-support-update.inc"

static unsigned checks=0,failures=0;
static void Check(bool b,const char* label){++checks;if(!b){++failures;printf("FAIL %s\n",label);}}
static Mat Consume(){Mat c=Identity();Check(ApplyDualActionC(c.m,true),"actual tracked consume eligible");return dualaction::Product(g_dualActionFrame.rightSourceWorld,c);}
int main(){
 const Mat local{{{-1,0,0,0},{0,0,-1,0},{0,-1,0,0},{0,0,0,1}}};
 cameraYaw=-16384;cameraPitch=3456;g_twoHandActive=1;
 for(unsigned verts:{8297u,11387u,11389u})for(int hands:{1,2}){
  key.vertices=verts;g_gunVerts=verts;g_handsStatus=hands;Check(Capture(local),"original source captured");
  g_handLastPos[0]={.2f,1.3f,-.65f};g_handDevYawUU=g_handDevPitchUU=0;
  UpdateSupportProducer(0,0);const Mat centre=Consume();
  g_handLastPos[0]={.31f,1.38f,-.65f};
  UpdateSupportProducer(0,0);const Mat steered=Consume();
  Check(g_handDevYawUU<0&&g_handDevPitchUU>0,"native aim producer follows left in HANDS1 and2");
  Check(Difference(centre,steered)>.01f,"actual render consumer follows left in HANDS1 and2");
  // Both consumers must match the same full tracking-space direction. Oracle
  // independently constructs the shortest rotation from -Z to the support ray.
  const gloves::V delta{.11f,.08f,-.30f};const float n=std::sqrt(gloves::Dot(delta,delta));
  const auto axis=gloves::Cross({0,0,-1},delta*(1.f/n));gloves::Q q;
  Check(gloves::Normalize({axis.x,axis.y,axis.z,1.f-delta.z/n},q),"oracle finite");
  auto pose=g_glovePose[1];pose.orientation=q;Mat desired;
  Check(trackedgrip::Desired(1,verts,pose,{g_centrePos[0],g_centrePos[1],g_centrePos[2]},g_centreYaw,
   g_baseYaw*(6.2831853f/65536.f),MetresToUU(),1,local,trackedgrip::NativeView(-1.57079633f,0),desired),"oracle desired");
  Check(Difference(steered,desired)<.001f,"render wrist equals supported full direction, not primary-only");
  // Invalid/backward support cannot fold the gun into the player's body.
  g_handLastPos[0]={.2f,1.3f,-.05f};g_handDevYawUU=g_handDevPitchUU=0;
  UpdateSupportProducer(0,0);const Mat backward=Consume();
  Check(g_handDevYawUU==0&&g_handDevPitchUU==0,"backward input retains primary aim");
  Check(Difference(backward,centre)<.001f,"backward render retains primary aim");
  // Off-hand loss, feature OFF and release preserve the primary tracked target.
  g_handLastPos[0]={.31f,1.38f,-.65f};g_handPositionValid[0]=false;
  Check(Difference(Consume(),centre)<.001f,"invalid support position cannot steer");g_handPositionValid[0]=true;
  g_trackedSupportAim=false;Check(Difference(Consume(),centre)<.001f,"OFF legacy primary target unchanged");g_trackedSupportAim=true;
  g_twoHandActive=0;Check(Difference(Consume(),centre)<.001f,"release primary target restored");g_twoHandActive=1;
  animated=true;Check(Difference(Consume(),centre)<.001f,"native animation ownership never overridden");animated=false;
 }
 // Pistol side-by-side support is deliberately excluded from the long-gun ray.
 key.vertices=5799;g_gunVerts=5799;Check(Capture(local),"pistol captured");
 const Mat pistol=Consume();g_handLastPos[0].x+=.15f;
 Check(Difference(Consume(),pistol)<.001f,"pistol close-support policy preserved");
 // Direction coherence under independent head/body frames and primary roll.
 key.vertices=11387;g_gunVerts=11387;
 Mat iv;skeletal::Inverse(iv.m,trackedgrip::NativeView(-1.57079633f,0).m);
 const Mat mount=dualaction::Product(local,iv);
 for(int hands:{1,2})for(float headYaw:{-.8f,0.f,.8f})for(float headPitch:{-.4f,.4f})
 for(float roll:{-.6f,0.f,.6f})for(float x:{-.11f,.11f})for(float y:{-.08f,.08f}){
  g_handsStatus=hands;cameraYaw=(int32_t)lroundf(headYaw*kRadToUU);cameraPitch=(int32_t)lroundf(headPitch*kRadToUU);
  Mat component=dualaction::Product(mount,trackedgrip::NativeView(cameraYaw/kRadToUU,0));
  Check(Capture(component),"grid native source");
  g_handAimOrientation[1]={0,0,std::sin(roll/2),std::cos(roll/2)};
  g_handLastPos[0]={.2f+x,1.3f+y,-.65f};g_handLastPos[1]={.2f,1.3f,-.35f};
  UpdateSupportProducer(headYaw,headPitch);const auto actual=Consume();
  const float length=std::sqrt(x*x+y*y+.09f);
  const int32_t yaw=(int32_t)lroundf((std::atan2(-x,.30f)-headYaw)*kRadToUU);
  const int32_t pitch=(int32_t)lroundf((std::asin(y/length)-headPitch)*kRadToUU);
  Check(std::abs(g_handDevYawUU-yaw)<=1&&std::abs(g_handDevPitchUU-pitch)<=1,"native supported direction analytic oracle");
  cameraPitch+=3000;Check(Difference(Consume(),actual)<.001f,"support ON retains head-pitch independence");cameraPitch-=3000;
  g_trackedSupportAim=false;const auto off=Consume();g_trackedSupportAim=true;
  Check(Difference(actual,off)>.01f,"left vector genuinely changes rendered target with primary roll");
 }
 // Mode OFF must retain the exact legacy native aim policy, including HANDS1.
 g_handAimOrientation[1]={0,0,0,1};g_handLastPos[0]={.31f,1.38f,-.65f};
 for(int hands:{1,2}){
  g_handsStatus=hands;g_trackedSupportAim=false;g_handDevYawUU=g_handDevPitchUU=0;
  UpdateSupportProducer(0,0);
  Check(hands==1?(g_handDevYawUU==0&&g_handDevPitchUU==0):(g_handDevYawUU<0&&g_handDevPitchUU>0),"OFF exact legacy producer policy");
 }g_trackedSupportAim=true;
 // Pure geometry controls reject nonfinite, zero, rear and invalid primary
 // without publishing an invented orientation; roll is retained at neutral ray.
 gloves::Q out{1,2,3,4};const auto old=out;
 for(gloves::V bad: {gloves::V{0,0,0},gloves::V{0,0,1},gloves::V{NAN,0,-1}}){
  Check(!trackedgrip::SupportOrientation({0,0,0,1},bad,out),"invalid/rear support ray rejected");
  Check(out.x==old.x&&out.y==old.y&&out.z==old.z&&out.w==old.w,"refusal leaves output unchanged");
 }
 Check(!trackedgrip::SupportOrientation({0,0,0,0},{0,0,-1},out),"invalid primary quaternion rejected");
 // Independent primary yaw/pitch/roll: final forward must equal the measured
 // ray, while the original XR arrays are never overwritten by either consumer.
 for(float px:{-.25f,.25f})for(float py:{-.2f,.2f})for(float pz:{-.3f,.3f}){
  gloves::Q primary;Check(gloves::Normalize({px,py,pz,1},primary),"primary normalized");
  const gloves::V delta{.1f,.05f,-.35f};
  Check(trackedgrip::SupportOrientation(primary,delta,out),"independent primary accepted");
  const auto forward=gloves::Rotate(out,{0,0,-1});const float len=std::sqrt(gloves::Dot(delta,delta));
  Check(std::fabs(forward.x-delta.x/len)<.00001f&&std::fabs(forward.y-delta.y/len)<.00001f&&
        std::fabs(forward.z-delta.z/len)<.00001f,"independent primary forward equals support direction");
 }
 g_handsStatus=1;g_twoHandActive=1;g_gunVerts=11387;g_handAimOrientation[1]={0,0,0,1};
 g_handLastPos[0]={.31f,1.38f,-.65f};
 const auto rawPrimary=g_handAimOrientation[1];const auto rawLeft=g_handLastPos[0];
 g_handLastPos[0]={.2f,1.3f,-.65f};UpdateSupportProducer(0,0);g_handLastPos[0]=rawLeft;g_yawSign=-1;g_pitchSign=-1;UpdateSupportProducer(0,0);
 Check(g_handDevYawUU>0&&g_handDevPitchUU<0,"configured native signs preserved");
 Check(g_handAimOrientation[1].x==rawPrimary.x&&g_handAimOrientation[1].w==rawPrimary.w&&
       g_handLastPos[0].x==rawLeft.x&&g_handLastPos[0].z==rawLeft.z,"raw XR poses never mutated");
 g_yawSign=g_pitchSign=1;
 // Before the TMD is found the same grip rules apply to the native gun pose.
 context=false;g_handsStatus=2;g_supportLine.Reset();g_handAimOrientation[1]={0,0,0,1};
 g_handLastPos[1]={.2f,1.3f,-.35f};g_handLastPos[0]={.14f,1.24f,-.60f};g_handDevYawUU=g_handDevPitchUU=0;
 UpdateSupportProducer(0,0);Check(std::abs(g_handDevYawUU)<=1&&std::abs(g_handDevPitchUU)<=1,"no jump at the grip without the TMD");
 g_handLastPos[0].x+=.08f;UpdateSupportProducer(0,0);Check(g_handDevYawUU<-1000,"second hand steers without the TMD");
 g_gunVerts=5799;g_handDevYawUU=g_handDevPitchUU=0;g_handLastPos[0]={.12f,1.28f,-.37f};
 UpdateSupportProducer(0,0);Check(g_handDevYawUU==0&&g_handDevPitchUU==0,"second hand never turns the pistol");
 g_trackedSupportAim=false;UpdateSupportProducer(0,0);Check(std::abs(g_handDevYawUU)>8000,"OFF keeps the old pistol policy");g_trackedSupportAim=true;
 printf("actual support producer+tracked consumer: checks=%u failures=%u\n",checks,failures);
 return failures?1:0;
}
