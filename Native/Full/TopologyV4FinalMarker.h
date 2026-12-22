#pragma once
#include <windows.h>
#include <string>
namespace topologyv4 {
struct FileIdentity { DWORD volume=0, high=0, low=0; };
struct FinalMarker { FileIdentity display, icons; };
enum class MarkerRead { Missing, Found, Invalid, Error };
enum class FileRemoval { Removed, Missing, Mismatch, Error };
struct MarkerLease {
 HANDLE handle = INVALID_HANDLE_VALUE;
 MarkerLease() = default;
 MarkerLease(const MarkerLease&) = delete;
 MarkerLease& operator=(const MarkerLease&) = delete;
 ~MarkerLease() { if (handle != INVALID_HANDLE_VALUE) CloseHandle(handle); }
};
// For regular files on filesystems with stable Windows file IDs. Adapter must
// hold the launcher mutex for marker capture, creation and each cleanup step.
bool captureFileIdentity(const std::wstring& path, FileIdentity& identity, DWORD& error);
bool createFinalMarkerNew(const std::wstring& path,const FinalMarker& marker,DWORD& error);
MarkerRead readFinalMarker(const std::wstring& path,FinalMarker& marker,DWORD& error);
// Reads marker payload and its identity from the same open, non-reparse handle.
MarkerRead readFinalMarkerBound(const std::wstring& path,FinalMarker& marker,FileIdentity& markerIdentity,DWORD& error);
MarkerRead openFinalMarkerLease(const std::wstring& path, MarkerLease& lease, FinalMarker& marker, FileIdentity& markerIdentity, DWORD& error);
bool deleteLeasedFinalMarker(MarkerLease& lease, DWORD& error);
// Opens with no sharing, compares identity using the same handle, and marks that
// handle for deletion. Never deletes a path replacement or a mismatching file.
FileRemoval removeMatchingFile(const std::wstring& path,const FileIdentity& expected,DWORD& error);
}
