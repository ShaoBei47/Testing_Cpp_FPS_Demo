#include "PlayerInteractionComponent.h"

#include "AWeaponBase.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interactable.h"
#include "InteractionPromptWidget.h"
#include "MyCharacter.h"

UPlayerInteractionComponent::UPlayerInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UPlayerInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	AddTickPrerequisiteActor(GetOwner());
	CastChecked<AMyCharacter>(GetOwner())->OnPlayerDeath.AddUObject(this, &UPlayerInteractionComponent::RemovePrompt);
}

void UPlayerInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CastChecked<AMyCharacter>(GetOwner())->OnPlayerDeath.RemoveAll(this);
	RemovePrompt();
	Super::EndPlay(EndPlayReason);
}

void UPlayerInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const AMyCharacter& Player = *CastChecked<AMyCharacter>(GetOwner());
	UpdatePrompt(Player, FindTarget(Player));
}

AActor* UPlayerInteractionComponent::FindTarget(const AMyCharacter& Player) const
{
	if (Player.IsDead() || !Player.InputEnabled() || !Player.IsLocallyControlled() || !Player.IsPlayerControlled())
	{
		return nullptr;
	}

	const UCameraComponent& Camera = *Player.GetFirstPersonCamera();
	const FVector Start = Camera.GetComponentLocation();
	const FVector End = Start + Camera.GetForwardVector() * 250.f;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(Interact), false, &Player);
	Query.AddIgnoredActor(Player.GetCurrentWeapon());
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_GameTraceChannel1, Query))
	{
		return nullptr;
	}

	// 交互体不挡开火射线，场景遮挡仍按可见性检查。
	if (GetWorld()->LineTraceTestByChannel(Start, Hit.ImpactPoint, ECC_Visibility, Query))
	{
		return nullptr;
	}
	return Hit.GetActor();
}

void UPlayerInteractionComponent::Interact()
{
	AMyCharacter& Player = *CastChecked<AMyCharacter>(GetOwner());
	AActor* Target = FindTarget(Player);
	if (IInteractable* Interactable = Cast<IInteractable>(Target))
	{
		Interactable->TryInteract(Player);
	}
	UpdatePrompt(Player, IsValid(Target) ? Target : nullptr);
}

void UPlayerInteractionComponent::RemovePrompt()
{
	if (PromptHUD)
	{
		PromptHUD->RemoveFromParent();
		PromptHUD = nullptr;
	}
}

void UPlayerInteractionComponent::UpdatePrompt(const AMyCharacter& Player, const AActor* Target)
{
	const IInteractable* Interactable = Cast<IInteractable>(Target);
	const FText Text = !Player.IsDead() && Interactable ? Interactable->GetInteractionPrompt(Player) : FText::GetEmpty();
	APlayerController* PC = Cast<APlayerController>(Player.GetController());
	if (!PromptHUD && !Text.IsEmpty() && PC && PC->IsLocalPlayerController())
	{
		PromptHUD = CreateWidget<UInteractionPromptWidget>(PC);
		if (PromptHUD)
		{
			PromptHUD->AddToPlayerScreen();
			PromptHUD->SetPositionInViewport(FVector2D(32, 100), false);
		}
	}
	if (PromptHUD)
	{
		PromptHUD->SetPrompt(Text);
	}
}
