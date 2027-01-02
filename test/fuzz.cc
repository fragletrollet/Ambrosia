// random jumps of every parameter of every part, notes coming and going, with a watchdog
#include <unistd.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#ifdef __SSE2__
#include <xmmintrin.h>
#endif
#include <memory>
#include <algorithm>
#include <cstring>
#define private public
#include "core/banks.h"
#include "core/engine.h"
#undef private
using namespace xxl;
static bool Odd(float x,float lim){ return !(fabsf(x)<=lim); }
void Look(Engine&e){ static int said=0; if(said>6) return; for(int v=0;v<16;++v){ Voice&o=e.voice_[v]; if(!o.active()) continue; 
 for(int i=0;i<2;++i) if(Odd(o.osc_[i].previous_note_,1e9)) {}
 if(Odd(o.note_,160)||Odd(o.drift_[0],2)) { ++said; printf("voice %d note %g target %g glide %g\n",v,o.note_,o.target_,o.smooth_[VOICE_GLIDE]); }
 for(int i=0;i<NUM_SLOT_SOURCES;++i) if(Odd(o.source_[i],2.01f)){ ++said; const float*p=e.part_[e.owner_[v]].params; printf("voice %d source %d = %g  envtype %g %g %g amp %g\n",v,i,o.source_[i],p[ENV1_TYPE],p[ENV2_TYPE],p[ENV3_TYPE],p[AMP_TYPE]); }
 } fflush(stdout); }
int main(int c,char**v){
#ifdef __SSE2__
 _mm_setcsr(_mm_getcsr()|0x8040);
#endif
 if(c<3) return 2; srand(atoi(v[1])); Engine e; static const xxl::WaveSet w=xxl::ReadyBanks(); e.SetWaves(&w); float a[12],b[12]; int bad=0; float pk=0;
 for(int t=0;t<atoi(v[2]);++t){ alarm(3);
  for(int k=0;k<40;++k){ int i=rand()%kNumHost,p,q; FromHost(i,&p,&q); auto&P=kParams[q]; int r=rand()%4; float x=r==0?P.min:r==1?P.max:P.min+(P.max-P.min)*(rand()/float(RAND_MAX)); e.Set(i,IsStepped(P.kind)?roundf(x):x);} 
  e.Set(SEQ_PLAY,rand()%4>0); if(rand()%4) e.Set(PATTERN,1);
  { PartPattern&q=e.pattern(rand()%2,rand()%8); q.length=1+rand()%(rand()%2?64:8); q.rate=rand()%10; for(int k=0;k<9;++k){ PatternStep&s=q.step[rand()%q.length]; s.bits=rand()%16; s.when=rand()%kNumWhens; s.note=rand()%121-60; s.chord[rand()%3]=rand()%97-48; s.micro=rand()%101-50; s.velocity=rand()/float(RAND_MAX); s.length=rand()%3?.05f+rand()%5:rand()%3?kTie:64; s.cv[rand()%2]=rand()%3-1; }
   for(int k=0;k<9;++k){ const int to=rand()%2?CHAIN_CHANCE+rand()%(SEQ_FILL-CHAIN_CHANCE+8):rand()%NUM_PARAMS; if(IsLockable(to)) q.Put({short(rand()%q.length),short(to),rand()%4?rand()/float(RAND_MAX):-1,rand()%2?0:rand()/float(RAND_MAX),(unsigned char)(rand()%2?0:rand()%kNumWhens)}); } if(!(rand()%20)) q.num_locks=0; }
  uint8_t m[3]={uint8_t((rand()%3?0x90:0x80)|rand()%16),uint8_t(rand()%128),uint8_t(rand()%128)}; e.Midi(m,3); if(rand()%5==0){uint8_t w[3]={0xe0,uint8_t(rand()%128),uint8_t(rand()%128)};e.Midi(w,3);} 
  if(rand()%9==0) e.SetHost(rand()%2,40+rand()%200,rand()%64-3,rand()%2);
  if(rand()%30==0){ static xxl::WaveSet z; z=w; z.count=1+rand()%8; std::swap(z.bank[rand()%8],z.bank[0]); e.SetWaves(rand()%4?&z:nullptr); }
  for(int n=rand()%40;n--;){ e.Render(a,b); Look(e); for(float x:a){ if(!std::isfinite(x)) ++bad; pk=fmaxf(pk,fabsf(x)); } } }
 printf("seed %s: not finite %d, peak %.3f\n",v[1],bad,pk); return bad!=0; }
