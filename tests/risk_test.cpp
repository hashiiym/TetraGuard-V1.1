#include <cassert>
#include <iostream>
#include "../firmware/TerraGuard/Risk.h"
using namespace tg;
int main(){
 assert(std::abs(moisture(3000,1500,2250)-50)<0.01);
 assert(std::abs(moisture(1500,3000,2250)-50)<0.01);
 assert(moisture(3000,1500,3500)==0);assert(moisture(3000,1500,1000)==100);
 assert(std::isnan(moisture(2000,2000,2000)));assert(!validRefs(0,2000));
 assert(std::abs(angle({0,0,1},{0,1,0})-90)<0.01);assert(angle({0,0,1},{0,0,1})==0);
 Reading r{40,1,0,true,true,true,true};assert(classify(r)==State::NORMAL);
 r.moisture=90;assert(classify(r)==State::WARNING);r.tilt=5;assert(classify(r)==State::CRITICAL);
 r.moisture=NAN;r.soilOk=false;r.tilt=11;assert(classify(r)==State::CRITICAL);
 r.tilt=1;assert(classify(r)==State::FAULT);r.soilEnabled=false;assert(classify(r)==State::NORMAL);
 r.creep=.5;assert(classify(r)==State::WARNING);r.imuOk=false;assert(classify(r)==State::FAULT);
 Decision d;for(int i=0;i<3;i++){d.update(State::NORMAL);}
 assert(d.state==State::NORMAL);
 assert(d.update(State::WARNING)==State::NORMAL);assert(d.update(State::WARNING)==State::WARNING);
 assert(d.update(State::CRITICAL)==State::CRITICAL);assert(d.update(State::FAULT)==State::CRITICAL);
 for(int i=0;i<3;i++){d.update(State::NORMAL);}
 assert(d.state==State::NORMAL);
 std::cout<<"Risk logic tests passed\n";
}
