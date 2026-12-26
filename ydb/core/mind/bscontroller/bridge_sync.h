#pragma once

#include <ydb/core/protos/bridge.pb.h>
#include <ydb/library/actors/core/monotonic.h>

#include <optional>

namespace NKikimr::NBsController {

inline void FenceBridgeGroup(NKikimrBridge::TGroupState& group, const NKikimrBridge::TClusterState& cluster) {
    if (group.GetClusterStateGeneration() < cluster.GetGeneration()) {
        group.SetClusterStateGeneration(cluster.GetGeneration());
    }
}

// A newly loaded controller has no previously processed generation, even if it
// received the storage configuration before the tablet finished loading.
inline bool NeedsBridgeSyncCheck(const NKikimrBridge::TClusterStateDetails& details, ui64 generation,
        std::optional<ui64> previousGeneration) {
    if (previousGeneration && *previousGeneration >= generation) {
        return false;
    }
    for (const auto& pile : details.GetPileSyncState()) {
        if (pile.GetUnsyncedBSC()) {
            return true;
        }
    }
    return false;
}

struct TBridgeStageCommit {
    std::optional<ui32> Generation;
    NActors::TMonotonic RetryAfter = NActors::TMonotonic::Zero();

    bool Finish(ui32 generation, bool success, NActors::TMonotonic now) {
        if (Generation != generation) {
            return false; // late reply for a replaced syncer
        }
        Generation.reset();
        RetryAfter = success ? NActors::TMonotonic::Zero() : now + TDuration::Seconds(1);
        return true;
    }
};

} // namespace NKikimr::NBsController
