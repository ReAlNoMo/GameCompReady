#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "LegacyActionIcons.h"
#include <propidl.h>
#include <gdiplus.h>
#include <cmath>
#include <algorithm>
namespace legacyicons {
namespace {
using namespace Gdiplus;
struct Path {
 GraphicsPath p; float x=0,y=0;
 void move(float a,float b){p.StartFigure();x=a;y=b;}
 void line(float a,float b){p.AddLine(x,y,a,b);x=a;y=b;}
 void arc(float r,float dx,float dy,bool sweep,bool large=false){
  float nx=x+dx,ny=y+dy,dist=std::sqrt(dx*dx+dy*dy); if(dist<0.0001f)return;
  r=std::max(r,dist/2); float h=std::sqrt(std::max(0.0f,r*r-dist*dist/4));
  float sign=(sweep!=large)?1.0f:-1.0f; float cx=(x+nx)/2-sign*dy/dist*h,cy=(y+ny)/2+sign*dx/dist*h;
  constexpr float pi=3.14159265358979323846f; float start=std::atan2(y-cy,x-cx)*180/pi;float end=std::atan2(ny-cy,nx-cx)*180/pi;float angle=end-start;
  if(sweep && angle<0)angle+=360;if(!sweep && angle>0)angle-=360;
  p.AddArc(cx-r,cy-r,2*r,2*r,start,angle);x=nx;y=ny;
 }
};
struct GdiPlusSession {
 ULONG_PTR token=0;
 GdiPlusSession(){GdiplusStartupInput input;if(GdiplusStartup(&token,&input,nullptr)!=Ok)token=0;}
 ~GdiPlusSession(){if(token)GdiplusShutdown(token);}
};
}
bool draw(HDC dc,const RECT& rect,UINT dpi,Icon icon,COLORREF color){
 static GdiPlusSession session;if(!session.token)return false;
 { Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);float size=std::min<float>(MulDiv(19,dpi,96),std::min(rect.right-rect.left,rect.bottom-rect.top));float factor=size/24.0f;
 g.TranslateTransform((rect.left+rect.right-size)/2.0f,(rect.top+rect.bottom-size)/2.0f);g.ScaleTransform(factor,factor);Pen pen(Color(255,GetRValue(color),GetGValue(color),GetBValue(color)),2.0f);pen.SetStartCap(LineCapRound);pen.SetEndCap(LineCapRound);pen.SetLineJoin(LineJoinRound);Path q;
 if(icon==Icon::Save){q.move(15.2f,3);q.arc(2,1.4f,.6f,true);q.line(20.4f,7.4f);q.arc(2,.6f,1.4f,true);q.line(21,19);q.arc(2,-2,2,true);q.line(5,21);q.arc(2,-2,-2,true);q.line(3,5);q.arc(2,2,-2,true);q.line(15.2f,3);q.p.CloseFigure();q.move(17,21);q.line(17,14);q.arc(1,-1,-1,false);q.line(8,13);q.arc(1,-1,1,false);q.line(7,21);q.move(7,3);q.line(7,7);q.arc(1,1,1,false);q.line(15,8);}
 else if(icon==Icon::Settings){q.move(9.671f,4.136f);q.arc(2.34f,4.659f,0,true);q.arc(2.34f,3.319f,1.915f,false);q.arc(2.34f,2.33f,4.033f,true);q.arc(2.34f,0,3.831f,false);q.arc(2.34f,-2.33f,4.033f,true);q.arc(2.34f,-3.319f,1.915f,false);q.arc(2.34f,-4.659f,0,true);q.arc(2.34f,-3.32f,-1.915f,false);q.arc(2.34f,-2.33f,-4.033f,true);q.arc(2.34f,0,-3.831f,false);q.arc(2.34f,2.33f,-4.033f,true);q.arc(2.34f,3.319f,-1.915f,false);q.p.StartFigure();q.p.AddEllipse(9,9,6,6);}
 else if(icon==Icon::Create){q.move(6,22);q.arc(2,-2,-2,true);q.line(4,4);q.arc(2,2,-2,true);q.line(14,2);q.arc(2.4f,1.704f,.706f,true);q.line(19.292f,6.294f);q.arc(2.4f,.708f,1.706f,true);q.line(20,20);q.arc(2,-2,2,true);q.line(6,22);q.p.CloseFigure();q.move(14,2);q.line(14,7);q.arc(1,1,1,false);q.line(20,8);q.move(9,15);q.line(15,15);q.move(12,18);q.line(12,12);}
 else if(icon==Icon::Delete){q.move(10,11);q.line(10,17);q.move(14,11);q.line(14,17);q.move(19,6);q.line(19,20);q.arc(2,-2,2,true);q.line(7,22);q.arc(2,-2,-2,true);q.line(5,6);q.move(3,6);q.line(21,6);q.move(8,6);q.line(8,4);q.arc(2,2,-2,true);q.line(14,2);q.arc(2,2,2,true);q.line(16,6);}
 else {q.move(4,3);q.line(20,3);q.arc(2,2,2,true);q.line(22,15);q.arc(2,-2,2,true);q.line(4,17);q.arc(2,-2,-2,true);q.line(2,5);q.arc(2,2,-2,true);q.p.CloseFigure();q.move(8,21);q.line(16,21);q.move(12,17);q.line(12,21);if(icon==Icon::Restore){pen.SetWidth(1.65f);q.move(8.7f,9);q.arc(3.5f,.8f,3.6f,true,true);q.move(8.7f,6.6f);q.line(8.7f,9.5f);q.line(11.6f,9.5f);}else{q.move(9,13);q.line(15,7);q.move(9,7);q.line(15,7);q.line(15,13);}}
 g.DrawPath(&pen,&q.p); }
 return true;
}
bool drawLaunch(HDC dc,const RECT& rect,UINT dpi,bool header,bool hovered,bool enabled){
 static GdiPlusSession session;if(!session.token)return false;
 Graphics g(dc);g.SetSmoothingMode(SmoothingModeAntiAlias);
 float size=std::min<float>(MulDiv(header?34:42,dpi,96),std::min(rect.right-rect.left,rect.bottom-rect.top));
 g.TranslateTransform((rect.left+rect.right-size)/2.0f,(rect.top+rect.bottom-size)/2.0f);
 float scale=size/(header?256.0f:174.0f);g.ScaleTransform(scale,scale);if(!header)g.TranslateTransform(-41,-41);
 if(header){GraphicsPath box;box.AddArc(5,5,78,78,180,90);box.AddArc(173,5,78,78,270,90);box.AddArc(173,173,78,78,0,90);box.AddArc(5,173,78,78,90,90);box.CloseFigure();SolidBrush bg(Color(255,25,27,30));Pen border(Color(255,84,89,99),3);g.FillPath(&bg,&box);g.DrawPath(&border,&box);}
 const bool hot=!header && enabled && hovered;
 const Color marksColor=header||enabled?(hot?Color(255,255,159,69):Color(255,243,244,246)):Color(255,105,110,117);
 const Color arrowColor=header||enabled?(hot?Color(255,255,197,125):Color(255,255,159,69)):Color(255,105,110,117);
 Pen white(marksColor,16); GraphicsPath marks;
 marks.AddLine(84,49,61,49);marks.AddBezier(61,49,53,49,49,53,49,61);marks.AddLine(49,61,49,84);
 marks.StartFigure();marks.AddLine(172,49,195,49);marks.AddBezier(195,49,203,49,207,53,207,61);marks.AddLine(207,61,207,84);
 marks.StartFigure();marks.AddLine(207,172,207,195);marks.AddBezier(207,195,207,203,203,207,195,207);marks.AddLine(195,207,172,207);
 marks.StartFigure();marks.AddLine(84,207,61,207);marks.AddBezier(61,207,53,207,49,203,49,195);marks.AddLine(49,195,49,172);g.DrawPath(&white,&marks);
 PointF points[]={{97,83},{174,128},{97,173}};GraphicsPath arrow;arrow.AddPolygon(points,3);SolidBrush orange(arrowColor);Pen outline(arrowColor,8);outline.SetLineJoin(LineJoinRound);g.FillPath(&orange,&arrow);g.DrawPath(&outline,&arrow);return true;
}
}
