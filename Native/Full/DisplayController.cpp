#include "DisplayController.h"
namespace launcher {
DisplayControllerStatus beginDisplaySession(const DisplayControllerPaths& paths,const DisplayControllerOps& ops) {
 if(ops.exists(paths.legacy))return DisplayControllerStatus::LegacyConflict;
 if(ops.exists(paths.display)||ops.exists(paths.icons)||ops.exists(paths.display+L".gaming"))return DisplayControllerStatus::AlreadySaved;
 if(!ops.saveDisplay())return DisplayControllerStatus::SaveDisplayFailed;
 // A failed or interrupted capture keeps the original display snapshot for recovery.
 if(!ops.saveIcons())return DisplayControllerStatus::SaveIconsFailed;
 if(!ops.applyMode())return DisplayControllerStatus::ApplyFailed;
 return DisplayControllerStatus::Applied;
}
DisplayControllerStatus restoreDisplaySession(const DisplayControllerPaths& paths,const DisplayControllerOps& ops) {
 if(ops.exists(paths.legacy))return DisplayControllerStatus::LegacyConflict;
 bool hasDisplay=ops.exists(paths.display),hasIcons=ops.exists(paths.icons);
 if(!hasDisplay&&!hasIcons)return ops.exists(paths.display+L".gaming") ? DisplayControllerStatus::IncompleteSnapshot : DisplayControllerStatus::NothingSaved;
 // Display restore deletes its own snapshot on success; icons remain independently retryable.
 if(hasDisplay&&!ops.restoreDisplay())return DisplayControllerStatus::RestoreDisplayFailed;
 if(!hasIcons)return DisplayControllerStatus::IncompleteSnapshot;
 if(!ops.restoreIcons())return DisplayControllerStatus::RestoreIconsFailed;
 if(!ops.removeIcons())return DisplayControllerStatus::CleanupFailed;
 return DisplayControllerStatus::Restored;
}
}
