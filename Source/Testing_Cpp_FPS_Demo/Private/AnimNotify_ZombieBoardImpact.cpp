#include "AnimNotify_ZombieBoardImpact.h"

#include "Components/SkeletalMeshComponent.h"
#include "ZombieCharacter.h"

UAnimNotify_ZombieBoardImpact::UAnimNotify_ZombieBoardImpact()
{
	bIsNativeBranchingPoint = true;
}

void UAnimNotify_ZombieBoardImpact::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (AZombieCharacter* Zombie = Cast<AZombieCharacter>(MeshComp->GetOwner()))
	{
		Zombie->CommitWindowBoardStrike(Animation);
	}
}
