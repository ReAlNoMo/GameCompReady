#pragma once
#include "TopologyV4FinalMarker.h"
#include <functional>
namespace topologyv4 {
// Caller holds the session mutex throughout. guardSession must reject legacy
// state, pending/invalid journal and a conflicting active session. Snapshot
// capture must validate content and capture both identities from open handles.
// readMarker must keep its validated marker handle open WITHOUT FILE_SHARE_DELETE
// through all cleanup steps; removeMarker must delete through that same handle.
// readFinalMarkerBound alone closes its handle and does not satisfy this contract.
struct FinalizeOps {
 std::function<bool()> guardSession;
 std::function<MarkerRead(FinalMarker&,FileIdentity&)> readMarker;
 std::function<bool(FinalMarker&)> captureVerifiedSnapshots;
 std::function<bool(const FinalMarker&)> createMarker;
 std::function<FileRemoval(const FileIdentity&)> removeDisplay;
 std::function<FileRemoval(const FileIdentity&)> removeIcons;
 std::function<FileRemoval(const FileIdentity&)> removeMarker;
};
enum class FinalizeResult { Complete, SessionConflict, NeedsVerifiedRestore, MarkerInvalid, MarkerReadError, SnapshotCaptureFailed, MarkerCreateFailed, MarkerChanged, DisplayMismatch, DisplayRemoveFailed, IconMismatch, IconRemoveFailed, MarkerRemoveFailed, InvalidOperations };
// verifiedRestore must only be true immediately after both display and icons
// have been restored and verified. A pre-existing marker may always resume.
FinalizeResult finalizeRestoredSession(const FinalizeOps& ops, bool verifiedRestore);
}
