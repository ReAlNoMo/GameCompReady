#pragma once
#include <windows.h>
#include <commctrl.h>
#include <map>
#include <vector>
namespace hover {
bool actionHot(HWND child);
struct Row { RECT bounds{}; HWND checkbox=nullptr; };
class Tracker {
public:
 explicit Tracker(HWND parent):parent_(parent){}
 ~Tracker();
 Tracker(const Tracker&)=delete; Tracker& operator=(const Tracker&)=delete;
 bool attachAction(HWND child);
 bool attachRowPart(HWND child,int row,HWND checkbox);
 void setRows(std::vector<Row> rows);
 void handleParentMouse(UINT message,LPARAM coordinates);
 void refreshRow(int row){invalidateRow(row);}
 bool rowHovered(int row) const;
 bool actionHovered(HWND child) const;
private:
 struct Entry { int row=-1; HWND checkbox=nullptr; };
 HWND parent_=nullptr,source_=nullptr,action_=nullptr; int row_=-1;
 std::map<HWND,Entry> children_;std::vector<Row> rows_;
 static LRESULT CALLBACK proc(HWND,UINT,WPARAM,LPARAM,UINT_PTR,DWORD_PTR);
 void clear(HWND source); void move(HWND source,const Entry& entry); void invalidateRow(int row);
};
}
