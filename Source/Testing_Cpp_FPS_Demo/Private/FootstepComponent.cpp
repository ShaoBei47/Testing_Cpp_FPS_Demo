#include "FootstepComponent.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundCue.h"
#include "UObject/ConstructorHelpers.h"

UFootstepComponent::UFootstepComponent()
{
	static ConstructorHelpers::FObjectFinder<USoundCue> Cue(TEXT("/Game/InfimaGames/ArtCore/Audio/Footsteps/SC_IG_CH_Footsteps_Random"));
	static ConstructorHelpers::FObjectFinder<USoundCue> ZombieCue(TEXT("/Game/XL_FPSPack/Common/Sound/Physical_Materials/Foot_Sounds/concrete_gritty/Walk_Concrete_Grit"));
	static ConstructorHelpers::FObjectFinder<USoundAttenuation> Attenuation(TEXT("/Game/Audio/ATT_ZombieFootsteps"));
	static ConstructorHelpers::FObjectFinder<USoundConcurrency> Concurrency(TEXT("/Game/Audio/CON_ZombieFootsteps"));
	Steps = Cue.Object;
	ZombieSteps = ZombieCue.Object;
	ZombieAttenuation = Attenuation.Object;
	ZombieConcurrency = Concurrency.Object;
}

void UFootstepComponent::BeginPlay()
{
	Super::BeginPlay();
	CastChecked<ACharacter>(GetOwner())->OnCharacterMovementUpdated.AddDynamic(this, &UFootstepComponent::OnMovementUpdated);
}

void UFootstepComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CastChecked<ACharacter>(GetOwner())->OnCharacterMovementUpdated.RemoveDynamic(this, &UFootstepComponent::OnMovementUpdated);
	Super::EndPlay(EndPlayReason);
}

void UFootstepComponent::OnMovementUpdated(float DeltaSeconds, FVector OldLocation, FVector OldVelocity)
{
	ACharacter* Character = CastChecked<ACharacter>(GetOwner());
	const UCharacterMovementComponent* Movement = Character->GetCharacterMovement();
	const float Speed = Movement->Velocity.Size2D();
	// 按地面实际位移累计步距，排除顶墙、空中翻窗和死亡停移。
	if (!Movement->IsMovingOnGround() || Speed < 10.f || DeltaSeconds <= 0.f)
	{
		Distance = 0.f;
		return;
	}

	const bool bPlayer = Character->IsPlayerControlled();
	const float Stride = bPlayer ? FMath::Clamp(Speed * .2f + 50.f, 90.f, 170.f)
		: FMath::Clamp(Speed * .2f + 40.f, 60.f, 110.f);
	Distance += FMath::Min(float(FVector::Dist2D(OldLocation, Character->GetActorLocation())), Speed * DeltaSeconds);
	if (Distance < Stride) return;
	Distance = FMath::Fmod(Distance, Stride);

	if (bPlayer)
	{
		UGameplayStatics::PlaySound2D(this, Steps, .48f, 1.f, 0.f, nullptr, Character, false);
	}
	else
	{
		const FVector Feet = Character->GetActorLocation() - FVector::UpVector * Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		UGameplayStatics::PlaySoundAtLocation(this, ZombieSteps, Feet, 1.1f, .78f, 0.f, ZombieAttenuation, ZombieConcurrency);
	}
}
