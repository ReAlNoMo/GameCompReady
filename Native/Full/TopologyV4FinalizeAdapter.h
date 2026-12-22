#pragma once
#include "TopologyV4Finalize.h"
namespace topologyv4 {
// The caller must hold the shared session mutex. Validation must parse and
// validate both snapshots using these exact open handles, without reopening paths.
class FinalizeAdapter {
public:
 using Validate = std::function<bool(HANDLE,HANDLE)>;
 FinalizeAdapter(std::wstring display, std::wstring icons, std::wstring marker, std::function<bool()> guard, Validate validate);
 ~FinalizeAdapter();
 FinalizeAdapter(const FinalizeAdapter&)=delete;
 FinalizeAdapter& operator=(const FinalizeAdapter&)=delete;
 FinalizeOps ops();
private:
 std::wstring display_, icons_, marker_; std::function<bool()> guard_; Validate validate_;
 HANDLE displayHandle_=INVALID_HANDLE_VALUE, iconsHandle_=INVALID_HANDLE_VALUE;
 MarkerLease markerLease_; FileIdentity markerIdentity_{}; DWORD error_=0;
 bool capture(FinalMarker&); MarkerRead readMarker(FinalMarker&,FileIdentity&);
 FileRemoval removeSnapshot(const std::wstring&,HANDLE&,const FileIdentity&);
 FileRemoval removeMarker(const FileIdentity&);
};
}
