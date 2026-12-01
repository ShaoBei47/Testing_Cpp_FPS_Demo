#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_ZombieBoardImpact.generated.h"

UCLASS(meta = (DisplayName = "Zombie Board Impact"))
class UAnimNotify_ZombieBoardImpact : public UAnimNotify
{
	GENERATED_BODY()

public:
	UAnimNotify_ZombieBoardImpact();
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
