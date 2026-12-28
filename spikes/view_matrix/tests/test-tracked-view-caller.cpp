// Compiles the verbatim production ApplyDualActionC body supplied by the driver.
// CPU contract only: real native bind/reference math, no device/game loading.
#include "../tracked_grip_wrist.h"
#include "../dual_hand_action_pose.h"
#include "../arm_natural.h"
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <algorithm>
using LONG=int32_t;using DWORD=uint32_t;using ULONGLONG=uint64_t;
template<class T>T Rd(T x){return x;}
constexpr DWORD GetCurrentThreadId(){return 7;}
constexpr ULONGLONG GetTickCount64(){return 100;}
template<class...T>void Log(const char*,T...){}
LONG g_dualHandActionPose=1,g_dualActionRenderThread=7,g_twoHandActive=0,g_sceneModeFrame=18,g_gunScalePct=100;
bool g_trackedGripWrist=true,g_trackedGripSupportContinuity=true;
bool g_glovePoseValid[2]{true,true};
gloves::Pose g_glovePose[2]{{{-.2f,1.3f,-.35f},{0,0,0,1}},{{.2f,1.3f,-.35f},{0,0,0,1}}};
gloves::Q g_handAimOrientation[2]{{0,0,0,1},{0,0,0,1}};
float g_centrePos[3]{.1f,1.6f,.2f},g_centreYaw=.7f;LONG g_baseYaw=-11473;
dualaction::Frame g_dualActionFrame;
dualaction::Key key{18,1,2,11387};
bool allowed=true;bool DualActionAllowed(){return allowed;}
dualaction::Key DualActionKey(){return key;}
constexpr unsigned AimHand(){return 1;}constexpr unsigned OffHand(){return 0;}
constexpr float MetresToUU(){return 69.078949f;}
int32_t cameraYaw=0,cameraPitch=0;
bool TrackedGripCamera(int32_t& yaw,int32_t& pitch){yaw=cameraYaw;pitch=cameraPitch;return true;}
#ifndef SUPPORT_PIPELINE_FIXTURE
int32_t g_weaponHolstered=0;
// Head-only regression isolates the new support feature's default-OFF path.
bool TrackedSupportAimOrientation(bool,gloves::Q&){return false;}
#endif
#include "production-caller.inc"

using armbind::Mat;
static Mat Identity(){Mat m{};for(unsigned i=0;i<4;++i)m.m[i][i]=1;return m;}
static float Difference(const Mat&a,const Mat&b){float e=0;for(unsigned i=0;i<4;++i)for(unsigned j=0;j<4;++j)e=std::max(e,std::fabs(a.m[i][j]-b.m[i][j]));return e;}
static bool Capture(const Mat& local){
 const auto& bind=armnatural::TmdBind();if(!bind.ready)return false;
 float skin[2][3][4];Mat inverse;
 skeletal::Inverse(inverse.m,bind.bind[9].m);
 armbind::ToGpu(dualaction::Product(inverse,dualhandreference::Left),skin[0]);
 skeletal::Inverse(inverse.m,bind.bind[51].m);
 armbind::ToGpu(dualaction::Product(inverse,*dualhandreference::Right(key.vertices)),skin[1]);
 return g_dualActionFrame.Capture(key,local,bind.bind[9],skin[0],bind.bind[51],skin[1]);
}
int main(int argc,char**argv){
 if(argc!=2)return 90;FILE*f=nullptr;if(fopen_s(&f,argv[1],"r")||!f)return 91;
 unsigned cases=0,failures=0,controls=0,yawFailures=0;float maxError=0;
 Mat previous[4][2]{};bool havePrevious[4][2]{};
 int yaw,pitch;Mat local;
 while(fscanf_s(f,"%d %d",&yaw,&pitch)==2){
  local=Identity();for(unsigned i=0;i<3;++i)for(unsigned j=0;j<3;++j)if(fscanf_s(f,"%f",&local.m[i][j])!=1)return 92;
  cameraYaw=yaw;
  for(unsigned vertices:{5799u,11387u,8297u,11389u})for(unsigned side=0;side<2;++side){
   key.vertices=vertices;if(!Capture(local))return 93;
   Mat a=Identity(),b=Identity();cameraPitch=0;
   if(!ApplyDualActionC(a.m,side!=0))return 94;
   cameraPitch=pitch;if(!ApplyDualActionC(b.m,side!=0))return 95;
   const auto error=Difference(a,b);maxError=std::max(error,maxError);++cases;
   if(error>.0003f)++failures;
   // Right and left poses are independent; moving the selected controller must
   // move its target. Moving the other controller must leave this target alone.
   auto& own=g_glovePose[side];auto& other=g_glovePose[1-side];
   own.position.x+=.1f;Mat ownC=Identity();ApplyDualActionC(ownC.m,side!=0);own.position.x-=.1f;
   if(Difference(b,ownC)<.01f)return 96;++controls;
   other.position.x+=.1f;Mat otherC=Identity();ApplyDualActionC(otherC.m,side!=0);other.position.x-=.1f;
   if(Difference(b,otherC)>.0003f)return 97;++controls;
   const auto ownQ=g_handAimOrientation[side];g_handAimOrientation[side]={0,.17364818f,0,.98480775f};
   Mat ownR=Identity();ApplyDualActionC(ownR.m,side!=0);g_handAimOrientation[side]=ownQ;
   if(Difference(b,ownR)<.01f)return 100;++controls;
   const auto otherQ=g_handAimOrientation[1-side];g_handAimOrientation[1-side]={.17364818f,0,0,.98480775f};
   Mat otherR=Identity();ApplyDualActionC(otherR.m,side!=0);g_handAimOrientation[1-side]=otherQ;
   if(Difference(b,otherR)>.0003f)return 101;++controls;
   // Compare the consumed wrist target, not a correction expressed in different
   // source spaces. Camera yaw varies across the three actual recorded samples.
   const auto source=side?g_dualActionFrame.rightSourceWorld:g_dualActionFrame.leftSourceWorld;
   const Mat target=dualaction::Product(source,b);
   const unsigned slot=vertices==5799?0:vertices==11387?1:vertices==8297?2:3;
   if(havePrevious[slot][side]&&Difference(target,previous[slot][side])>.001f)++yawFailures;
   previous[slot][side]=target;havePrevious[slot][side]=true;
   Mat shifted=local;shifted.m[3][0]=13;shifted.m[3][1]=-29;shifted.m[3][2]=6;
   if(!Capture(shifted))return 102;Mat shiftedC=Identity();ApplyDualActionC(shiftedC.m,side!=0);
   const auto shiftedSource=side?g_dualActionFrame.rightSourceWorld:g_dualActionFrame.leftSourceWorld;
   if(Difference(target,dualaction::Product(shiftedSource,shiftedC))>.001f)return 103;
   if(!Capture(local))return 104;++controls;
   // Existing gate/OFF path must leave its input matrix byte-equivalent.
   g_dualHandActionPose=0;Mat untouched=Identity();untouched.m[3][0]=123;auto expected=untouched;
   if(ApplyDualActionC(untouched.m,side!=0)||Difference(untouched,expected))return 98;
   g_dualHandActionPose=1;++controls;
  }
 }
 fclose(f);if(!cases)return 99;
 printf("actual-caller head-pitch invariance: cases=%u failures=%u cross-sample-yaw-failures=%u independent/OFF/translation controls=%u maxError=%.9g\n",cases,failures,yawFailures,controls,maxError);
 return failures||yawFailures?1:0;
}
