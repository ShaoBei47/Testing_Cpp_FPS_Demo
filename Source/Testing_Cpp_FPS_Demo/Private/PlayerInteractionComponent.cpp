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
	AMyCharacter& Player = *CastChecked<AMyCharacter>(GetOwner());
	AActor* Target = FindTarget(Player);
	if (AActor* Held = HeldTarget.Get())
	{
		IInteractable* Interaction = CastChecked<IInteractable>(Held);
		const float Duration = Interaction->GetHoldDuration();
		if (Held != Target || !Interaction->CanHoldInteraction(Player))
		{
			StopInteraction();
		}
		else if (GetWorld()->GetTimeSeconds() - HoldStartedAt >= Duration)
		{
			if (Interaction->TryInteract(Player) && IsValid(Held) && Interaction->CanHoldInteraction(Player))
			{
				HoldStartedAt += Duration;
			}
			else
			{
				StopInteraction();
			}
		}
	}
	UpdatePrompt(Player, IsValid(Target) ? Target : nullptr);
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
	StopInteraction();
	AMyCharacter& Player = *CastChecked<AMyCharacter>(GetOwner());
	AActor* Target = FindTarget(Player);
	if (IInteractable* Interactable = Cast<IInteractable>(Target))
	{
		if (Interactable->GetHoldDuration() <= 0.f)
		{
			Interactable->TryInteract(Player);
		}
		else if (Interactable->CanHoldInteraction(Player))
		{
			HeldTarget = Target;
			HoldStartedAt = GetWorld()->GetTimeSeconds();
		}
	}
	UpdatePrompt(Player, IsValid(Target) ? Target : nullptr);
}

void UPlayerInteractionComponent::RemovePrompt()
{
	StopInteraction();
	if (PromptHUD)
	{
		PromptHUD->RemoveFromParent();
		PromptHUD = nullptr;
	}
}

void UPlayerInteractionComponent::StopInteraction()
{
	HeldTarget.Reset();
	HoldStartedAt = 0.0;
}

void UPlayerInteractionComponent::UpdatePrompt(const AMyCharacter& Player, const AActor* Target)
{
	const IInteractable* Interactable = Cast<IInteractable>(Target);
	FText Text = !Player.IsDead() && Interactable ? Interactable->GetInteractionPrompt(Player) : FText::GetEmpty();
	if (Interactable && HeldTarget.Get() == Target)
	{
		const double Progress = (GetWorld()->GetTimeSeconds() - HoldStartedAt) / Interactable->GetHoldDuration();
		Text = FText::Format(NSLOCTEXT("Interaction", "HoldProgress", "{0} · {1}%"), Text, FMath::FloorToInt(Progress * 100));
	}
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
		const bool bHold = Interactable && Interactable->GetHoldDuration() > 0.f && Interactable->CanHoldInteraction(Player);
		PromptHUD->SetPrompt(Text, bHold, Player.GetInteractionKey());
	}
}
