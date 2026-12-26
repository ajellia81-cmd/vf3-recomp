# December 24–25 offline backport (iOS)

Backport mr-finster/vf3-recomp@97fc3f21 and @0cf84af6 for tile placement pacing at credits/ranking, and @db0a8d70 for deferred first 3D GPU verification. Keep original scene and colour comparisons.

The last device-confirmed colour/iOS source was used as baseline (7ba5f2a58483bcab8ab0d2782aee232dece32ae5). That iOS port did not have the desktop Practice mode, so Guard→Counter, the phantom-hit fixes, the VF2 Counter Hit Practice stall and Secret Akira dummy fixes, and the VF1 Practice replay change were not independently applicable. No expansion to online, Kids, Team Battle, optional rendering or costumes. No game input archive is used by CI; device gameplay needs separate verification.
