# DeadWeight
DeadWeight source code (since 5mods is being mildly annoying)

# How it works:

*CTaskNMBehaviour::WantsToRagdoll* is called for every single attempt the game makes to ragdoll a ped and returns an event score, *0.0f* is "don't activate".

**(The section below is speculation, since the function seems to be split into chunks by Arxan and my understanding is still a bit slim)**

In *WantsToRagdoll* there is a check if the trigger type is *RAGDOLL_TRIGGER_BULLET*, if it is and the config flag *CPED_CONFIG_FLAG_DontActivateRagdollFromBulletImpact* is set they will not ragdoll. 

I was originally going to try just spam-set *CPED_CONFIG_FLAG_DontActivateRagdollFromBulletImpact* but that doesn't work, so I chose to hook *WantsToRagdoll*, check if the trigger type was anything impact related and returned the event score *12.0f* instead of what the original would return.
