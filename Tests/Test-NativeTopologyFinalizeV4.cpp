#include "../Native/Full/TopologyV4Finalize.h"
#include <cassert>
using namespace topologyv4;
int main() {
 bool markerExists=false, display=true, icons=true, failIcons=false, failMarker=false, guard=true; int removals=0;
 FinalMarker saved{{1,0,1},{1,0,2}};
 FinalizeOps ops;
 ops.guardSession=[&](){return guard;};
 ops.readMarker=[&](FinalMarker& out,FileIdentity& identity){if(!markerExists)return MarkerRead::Missing;out=saved;identity={1,0,3};return MarkerRead::Found;};
 ops.captureVerifiedSnapshots=[&](FinalMarker& out){if(!display||!icons)return false;out=saved;return true;};
 ops.createMarker=[&](const FinalMarker&){if(markerExists)return false;markerExists=true;return true;};
 ops.removeDisplay=[&](const FileIdentity&){++removals;if(!display)return FileRemoval::Missing;display=false;return FileRemoval::Removed;};
 ops.removeIcons=[&](const FileIdentity&){++removals;if(failIcons)return FileRemoval::Error;if(!icons)return FileRemoval::Missing;icons=false;return FileRemoval::Removed;};
 ops.removeMarker=[&](const FileIdentity& identity){assert(identity.low==3);if(failMarker)return FileRemoval::Error;markerExists=false;return FileRemoval::Removed;};
 guard=false;assert(finalizeRestoredSession(ops,true)==FinalizeResult::SessionConflict&&removals==0);guard=true;
 assert(finalizeRestoredSession(ops,false)==FinalizeResult::NeedsVerifiedRestore&&removals==0);
 failIcons=true;assert(finalizeRestoredSession(ops,true)==FinalizeResult::IconRemoveFailed&&!display&&icons&&markerExists);
 failIcons=false;failMarker=true;assert(finalizeRestoredSession(ops,false)==FinalizeResult::MarkerRemoveFailed&&!display&&!icons&&markerExists);
 failMarker=false;assert(finalizeRestoredSession(ops,false)==FinalizeResult::Complete&&!markerExists);
 display=true;icons=true;markerExists=true;ops.removeDisplay=[](const FileIdentity&){return FileRemoval::Mismatch;};
 assert(finalizeRestoredSession(ops,false)==FinalizeResult::DisplayMismatch&&display&&icons&&markerExists);
 ops.readMarker=[](FinalMarker&,FileIdentity&){return MarkerRead::Invalid;};int prior=removals;
 assert(finalizeRestoredSession(ops,true)==FinalizeResult::MarkerInvalid&&removals==prior);
}
