#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include "UiIcons.h"
#include <propidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <initializer_list>

namespace uiicons {
namespace {
using namespace Gdiplus;
struct GdiPlusSession {
 ULONG_PTR token=0;
 GdiPlusSession(){GdiplusStartupInput input;if(GdiplusStartup(&token,&input,nullptr)!=Ok)token=0;}
 ~GdiPlusSession(){if(token)GdiplusShutdown(token);}
};

void stroke(Graphics& graphics,Pen& pen,std::initializer_list<PointF> points){
 graphics.DrawLines(&pen,points.begin(),static_cast<INT>(points.size()));
}
void roundedRectangle(GraphicsPath& path,float left,float top,float width,float height,float diameter){
 path.AddArc(left,top,diameter,diameter,180,90);
 path.AddArc(left+width-diameter,top,diameter,diameter,270,90);
 path.AddArc(left+width-diameter,top+height-diameter,diameter,diameter,0,90);
 path.AddArc(left,top+height-diameter,diameter,diameter,90,90);
 path.CloseFigure();
}
void capsule(Graphics& graphics,Pen& pen,float left,float top,float width,float height){
 GraphicsPath path;
 roundedRectangle(path,left,top,width,height,5);
 graphics.DrawPath(&pen,&path);
}
}
bool draw(HDC dc,const RECT& bounds,UINT dpi,Icon icon,COLORREF color,int logicalSize,COLORREF accent){
 static GdiPlusSession session;
 if(!session.token)return false;
 const float size=std::min<float>(MulDiv(logicalSize,dpi?dpi:96,96),
  std::min(bounds.right-bounds.left,bounds.bottom-bounds.top));
 if(size<=0)return false;

 Graphics g(dc);
 g.SetSmoothingMode(SmoothingModeAntiAlias);
 g.TranslateTransform((bounds.left+bounds.right-size)/2.0f,(bounds.top+bounds.bottom-size)/2.0f);
 g.ScaleTransform(size/24.0f,size/24.0f);
 const Color ink(255,GetRValue(color),GetGValue(color),GetBValue(color));
 Pen pen(ink,2.2f);
 pen.SetStartCap(LineCapRound);
 pen.SetEndCap(LineCapRound);
 pen.SetLineJoin(LineJoinRound);
 SolidBrush fill(ink);
 switch(icon){
  case Icon::Settings:{
   constexpr float knobs[]={8,16,10};
   for(int i=0;i<3;++i){
    const float y=5.5f+6.5f*i,x=knobs[i];
    if(x-3.1f>3.0f)g.DrawLine(&pen,3.0f,y,x-3.1f,y);
    if(x+3.1f<21.0f)g.DrawLine(&pen,x+3.1f,y,21.0f,y);
    g.DrawEllipse(&pen,x-2.7f,y-2.7f,5.4f,5.4f);
   }
   break;}
  case Icon::Create:
   capsule(g,pen,3,3,18,18);
   g.DrawLine(&pen,3,8,21,8);
   g.FillEllipse(&fill,6.0f,5.0f,1.3f,1.3f);
   g.DrawLine(&pen,8,14,16,14);
   g.DrawLine(&pen,12,10,12,18);
   break;
  case Icon::Save:
   capsule(g,pen,3,3,18,18);
   stroke(g,pen,{{8,14},{11,17},{17,10}});
   g.DrawLine(&pen,7,7,17,7);
   break;
  case Icon::Delete:
   stroke(g,pen,{{5,8},{7,20},{17,20},{19,8}});
   g.DrawLine(&pen,3,7,21,7);
   g.DrawLine(&pen,8,3,16,3);
   g.DrawLine(&pen,12,10,12,16);
   break;
  case Icon::Shortcut:
   stroke(g,pen,{{12,5},{4,5},{4,20},{19,20},{19,12}});
   stroke(g,pen,{{15,4},{21,4},{21,10}});
   g.DrawLine(&pen,10,15,21,4);
   g.DrawLine(&pen,7,17,9,17);
   break;
  case Icon::Restore:
   capsule(g,pen,2,3,20,14);
   g.DrawLine(&pen,12,17,12,21);
   g.DrawLine(&pen,8,21,16,21);
   pen.SetWidth(1.9f);
   g.DrawArc(&pen,8.0f,6.0f,8.0f,7.0f,190.0f,255.0f);
   stroke(g,pen,{{7.5f,7},{8,10},{11,9.5f}});
   break;
  case Icon::Scan:{
   GraphicsPath window;
   roundedRectangle(window,7.0f,8.5f,10.0f,7.5f,2.0f);
   pen.SetWidth(1.6f);
   g.DrawPath(&pen,&window);
   g.DrawLine(&pen,7.5f,11.0f,16.5f,11.0f);
   if(accent!=CLR_INVALID)pen.SetColor(Color(255,GetRValue(accent),GetGValue(accent),GetBValue(accent)));
   pen.SetWidth(1.8f);
   g.DrawArc(&pen,2.6f,2.6f,18.8f,18.8f,38.0f,288.0f);
   stroke(g,pen,{{17.0f,6.5f},{20.8f,8.4f},{20.5f,4.1f}});
   break;}
  case Icon::Info:
   capsule(g,pen,3,3,18,18);
   g.FillEllipse(&fill,10.6f,6.2f,2.8f,2.8f);
   stroke(g,pen,{{10,11},{12,11},{12,17},{15,17}});
   g.DrawLine(&pen,10,17,12,17);
   break;
  case Icon::ChevronDown:
   pen.SetWidth(3.2f);
   stroke(g,pen,{{5,9},{12,16},{19,9}});
   break;
  case Icon::ChevronRight:
   pen.SetWidth(3.2f);
   stroke(g,pen,{{9,5},{16,12},{9,19}});
   break;
  case Icon::Stop:
   pen.SetWidth(1.7f);
   stroke(g,pen,{{8,2},{16,2},{22,8},{22,16},{16,22},{8,22},{2,16},{2,8},{8,2}});
   g.FillRectangle(&fill,8.0f,8.0f,8.0f,8.0f);
   break;
  case Icon::Check:
   pen.SetWidth(3.2f);
   stroke(g,pen,{{4,12},{9,17},{20,6}});
   break;
 }
 return true;
}
bool drawCategory(HDC dc,const RECT& bounds,UINT dpi,CategoryIcon icon,bool enabled){
 if(icon==CategoryIcon::None)return false;
 static GdiPlusSession session;
 if(!session.token)return false;
 const float size=std::min<float>(MulDiv(16,dpi?dpi:96,96),
  std::min(bounds.right-bounds.left,bounds.bottom-bounds.top));
 if(size<=0)return false;

 Graphics g(dc);
 g.SetSmoothingMode(SmoothingModeAntiAlias);
 g.TranslateTransform((bounds.left+bounds.right-size)/2.0f,(bounds.top+bounds.bottom-size)/2.0f);
 g.ScaleTransform(size/24.0f,size/24.0f);
 const Color ink=enabled?Color(255,235,237,240):Color(255,150,157,166);
 const Color accent=enabled?Color(255,255,159,69):Color(255,201,133,77);
 Pen pen(ink,2.4f);
 pen.SetStartCap(LineCapRound);
 pen.SetEndCap(LineCapRound);
 pen.SetLineJoin(LineJoinRound);
 SolidBrush silver(ink),orange(accent);
 GraphicsPath outline;
 switch(icon){
  case CategoryIcon::None:
   return false;
  case CategoryIcon::Platform:
   capsule(g,pen,2.8f,3.8f,18.4f,16.4f);
   g.DrawLine(&pen,3.3f,8.5f,20.7f,8.5f);
   g.FillRectangle(&orange,13.2f,13.0f,5.1f,4.2f);
   break;
  case CategoryIcon::Game:
   outline.AddBezier(7.0f,6.0f,9.0f,6.0f,9.4f,7.0f,12.0f,7.0f);
   outline.AddBezier(12.0f,7.0f,14.6f,7.0f,15.0f,6.0f,17.0f,6.0f);
   outline.AddBezier(17.0f,6.0f,20.4f,6.0f,22.0f,11.4f,22.0f,16.1f);
   outline.AddBezier(22.0f,16.1f,22.0f,19.5f,19.5f,20.3f,17.0f,17.8f);
   outline.AddBezier(17.0f,17.8f,15.1f,15.9f,15.1f,15.9f,12.0f,15.9f);
   outline.AddBezier(12.0f,15.9f,8.9f,15.9f,8.9f,15.9f,7.0f,17.8f);
   outline.AddBezier(7.0f,17.8f,4.5f,20.3f,2.0f,19.5f,2.0f,16.1f);
   outline.AddBezier(2.0f,16.1f,2.0f,11.4f,3.6f,6.0f,7.0f,6.0f);
   outline.CloseFigure();
   g.DrawPath(&pen,&outline);
   pen.SetWidth(1.9f);
   g.DrawLine(&pen,5.6f,11.6f,9.8f,11.6f);
   g.DrawLine(&pen,7.7f,9.5f,7.7f,13.7f);
   g.FillEllipse(&orange,14.0f,11.4f,2.7f,2.7f);
   g.FillEllipse(&orange,17.3f,9.2f,2.7f,2.7f);
   break;
  case CategoryIcon::DesktopTool:
   for(int row=0;row<2;++row){
    for(int col=0;col<2;++col){
     GraphicsPath tile;
     roundedRectangle(tile,2.8f+col*9.7f,2.8f+row*9.7f,8.7f,8.7f,3.5f);
     g.FillPath(row==0&&col==1?&orange:&silver,&tile);
    }
   }
   break;
  case CategoryIcon::VoiceChat:
   outline.AddArc(2.7f,3.8f,6.0f,6.0f,180,90);
   outline.AddArc(15.3f,3.8f,6.0f,6.0f,270,90);
   outline.AddArc(15.3f,11.0f,6.0f,6.0f,0,90);
   outline.AddLine(18.3f,17.0f,11.0f,17.0f);
   outline.AddLine(11.0f,17.0f,5.4f,21.0f);
   outline.AddLine(5.4f,21.0f,5.4f,16.3f);
   outline.AddBezier(5.4f,16.3f,3.7f,15.8f,2.7f,14.5f,2.7f,12.8f);
   outline.CloseFigure();
   g.DrawPath(&pen,&outline);
   g.FillEllipse(&orange,7.7f,8.8f,3.2f,3.2f);
   g.FillEllipse(&orange,13.1f,8.8f,3.2f,3.2f);
   break;
 }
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
