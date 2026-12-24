#pragma once
#include <cmath>
namespace masscore {
struct Platformer {
 double x=2,y=0,vx=0,vy=0;
 unsigned rings=0; bool grounded=true,finished=false;
 bool collected[12]={};
 void tick(double dt,bool left,bool right,bool jump){
  if(finished||dt<=0)return;
  if(dt>0.05)dt=0.05;
  double direction=int(right)-int(left);
  vx+=direction*24*dt;
  if(!direction)vx*=std::exp(-5*dt);
  if(vx>12)vx=12;if(vx< -12)vx=-12;
  if(jump&&grounded){vy=11;grounded=false;}
  vy-=25*dt;x+=vx*dt;y+=vy*dt;
  if(x<0){x=0;vx=0;}
  if(y<=0){y=0;vy=0;grounded=true;}
  for(unsigned i=0;i<12;++i){
   double rx=5+i*4,ry=i%3==0?2.0:0.6;
   if(!collected[i]&&std::abs(x-rx)<0.7&&std::abs(y+0.6-ry)<0.9){collected[i]=true;++rings;}
  }
  if(x>=56){x=56;finished=true;}
 }
};
}
