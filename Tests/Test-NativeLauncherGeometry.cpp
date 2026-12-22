#include "../Native/Full/LauncherGeometry.h"
#include <cassert>
#include <iostream>
int main(){
 using geometry::Monitor;std::vector<Monitor> m{{L"left",{-1920,0,0,1040},false,96},{L"main",{0,0,2560,1400},true,144},{L"right",{2560,-200,4480,840},false,192}};
 assert(geometry::select(m,L"LEFT")==0);assert(geometry::select(m,L"missing")==1);assert(geometry::select({},L"")==0);
 RECT a=geometry::calculate(m[0],false);assert(a.left==-1920&&a.right==-1064&&a.top==0&&a.bottom==1040);
 RECT b=geometry::calculate(m[1],true);assert(b.right==2560&&b.left==1276&&b.bottom==1400);
 RECT c=geometry::calculate(m[2],false);assert(c.left==2560&&c.right==4272&&c.top==-200&&c.bottom==840);
 RECT d=geometry::calculate(Monitor{L"small",{-800,-600,0,0},false,192},true);assert(d.left==-800&&d.right==0&&d.top==-600&&d.bottom==0);
 m[1].primary=false;assert(geometry::select(m,L"absent")==0);
 std::cout<<"Monitor fallback, work-area height, negative coordinates and DPI passed\n";
}
