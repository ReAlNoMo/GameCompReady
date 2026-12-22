#include "TopologyV4Finalize.h"
namespace topologyv4 {
FinalizeResult finalizeRestoredSession(const FinalizeOps& ops, bool verifiedRestore) {
 if (!ops.guardSession || !ops.readMarker || !ops.captureVerifiedSnapshots || !ops.createMarker || !ops.removeDisplay || !ops.removeIcons || !ops.removeMarker) return FinalizeResult::InvalidOperations;
 if (!ops.guardSession()) return FinalizeResult::SessionConflict;
 FinalMarker marker{};
 FileIdentity markerIdentity{};
 switch (ops.readMarker(marker,markerIdentity)) {
 case MarkerRead::Invalid: return FinalizeResult::MarkerInvalid;
 case MarkerRead::Error: return FinalizeResult::MarkerReadError;
 case MarkerRead::Missing:
  if (!verifiedRestore) return FinalizeResult::NeedsVerifiedRestore;
  if (!ops.captureVerifiedSnapshots(marker)) return FinalizeResult::SnapshotCaptureFailed;
  if (!ops.createMarker(marker)) return FinalizeResult::MarkerCreateFailed;
  {
   FinalMarker published{};
   if (ops.readMarker(published,markerIdentity) != MarkerRead::Found ||
       published.display.volume!=marker.display.volume || published.display.high!=marker.display.high || published.display.low!=marker.display.low ||
       published.icons.volume!=marker.icons.volume || published.icons.high!=marker.icons.high || published.icons.low!=marker.icons.low)
    return FinalizeResult::MarkerChanged;
  }
  break;
 case MarkerRead::Found: break;
 }
 auto display = ops.removeDisplay(marker.display);
 if (display == FileRemoval::Mismatch) return FinalizeResult::DisplayMismatch;
 if (display == FileRemoval::Error) return FinalizeResult::DisplayRemoveFailed;
 auto icons = ops.removeIcons(marker.icons);
 if (icons == FileRemoval::Mismatch) return FinalizeResult::IconMismatch;
 if (icons == FileRemoval::Error) return FinalizeResult::IconRemoveFailed;
 if (ops.removeMarker(markerIdentity) != FileRemoval::Removed) return FinalizeResult::MarkerRemoveFailed;
 return FinalizeResult::Complete;
}
}
