#include "DisplayFlow.h"
namespace displayflow {
Result restore(const Ops& ops) {
 Result r;if(!ops.pending||!ops.recover||!ops.reset)return r;
 DWORD error=0;auto state=ops.pending(error);if(state==Pending::Error){r.outcome=Outcome::InspectionFailed;r.error=error;return r;}if(state==Pending::Missing){r.outcome=Outcome::LegacyNeeded;return r;}
 r.details=ops.recover();r.error=r.details.error;using namespace topologyv4;
 if(r.details.guard!=GuardStatus::Ready || (r.details.lifecycle!=LifecycleResult::NoPendingRecovery && r.details.lifecycle!=LifecycleResult::RecoverySucceededResetRequired && r.details.lifecycle!=LifecycleResult::Success)){r.outcome=Outcome::RecoveryFailed;return r;}
 error=0;state=ops.pending(error);if(state==Pending::Error){r.outcome=Outcome::InspectionFailed;r.error=error;return r;}if(state==Pending::Missing){r.outcome=Outcome::RecoveryCompleted;return r;}
 r.details=ops.reset();r.error=r.details.error;r.outcome=(r.details.guard==GuardStatus::Ready&&r.details.lifecycle==LifecycleResult::RestoredSnapshotsRetained&&r.details.finalize==FinalizeResult::Complete)?Outcome::Restored:Outcome::ResetFailed;return r;
}
}
