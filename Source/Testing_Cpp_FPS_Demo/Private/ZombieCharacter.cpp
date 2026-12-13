#include "ZombieCharacter.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "ZombieAIController.h"
#include "ZombieEntryWindow.h"

AZombieCharacter::AZombieCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(30.0f, 80.0f);
	GetCapsuleComponent()->SetCanEverAffectNavigation(false);
	GetMesh()->SetCanEverAffectNavigation(false);
	GetMesh()->SetRelativeLocation(FVector(0.0, 0.0, -80.0));
	GetMesh()->SetRelativeRotation(FRotator(0.0, -90.0, 0.0));
	GetCharacterMovement()->MaxWalkSpeed = 200.0f;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	bUseControllerRotationYaw = false;
	AIControllerClass = AZombieAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AZombieCharacter::BeginPlay()
{
	CurrentHealth = MaxHealth;
	Super::BeginPlay();
}

bool AZombieCharacter::BeginWindowVault(const AZombieEntryWindow& Window)
{
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	const TOptional<FVector> Landing = FindVaultLanding(Window);
	if (!Anim || !WindowVaultMontage || !Window.IsClaimedBy(this) || Window.HasBoards() || !Landing.IsSet())
	{
		UE_LOG(LogTemp, Warning, TEXT("Zombie vault unavailable: anim=%s montage=%s claimed=%d"), *GetNameSafe(Anim), *GetNameSafe(WindowVaultMontage), Window.IsClaimedBy(this));
		return false;
	}

	const FVector CapsuleOffset(0.0, 0.0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.0f);
	VaultStart = Window.GetVaultStart() + CapsuleOffset;
	VaultLanding = Landing.GetValue();
	const FVector DefaultLanding = Window.GetInsideLanding() + CapsuleOffset;
	VaultLandingOffset = VaultLanding - DefaultLanding;
	VaultLift = Window.GetVaultLift();
	const FRotator Facing = (DefaultLanding - VaultStart).Rotation();
	FHitResult Hit;
	SetActorLocationAndRotation(VaultStart, Facing, true, &Hit);
	if (Hit.IsValidBlockingHit() || !GetActorLocation().Equals(VaultStart, 1.0))
	{
		UE_LOG(LogTemp, Warning, TEXT("Zombie could not align for vault: %s at %s expected %s"), *GetNameSafe(Hit.GetActor()), *GetActorLocation().ToString(), *VaultStart.ToString());
		return false;
	}

	// The montage supplies the pose. Swept movement drives the capsule over the sill.
	VaultDuration = Anim->Montage_Play(WindowVaultMontage);
	if (VaultDuration <= 0.0f)
	{
		UE_LOG(LogTemp, Warning, TEXT("Zombie could not play vault montage %s"), *GetNameSafe(WindowVaultMontage));
		return false;
	}
	VaultRootDistance = WindowVaultMontage->ExtractRootMotionFromTrackRange(
		0.0f, WindowVaultMontage->GetPlayLength(), FAnimExtractContext()).GetTranslation().Size2D();
	VaultMeshOffset = GetMesh()->GetRelativeLocation();
	FOnMontageEnded MontageEnded;
	MontageEnded.BindUObject(this, &AZombieCharacter::OnVaultMontageEnded);
	Anim->Montage_SetEndDelegate(MontageEnded, WindowVaultMontage);
	VaultElapsed = 0.0f;
	bVaultInterrupted = false;
	bVaulting = true;
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetMovementMode(MOVE_Flying);
	UE_LOG(LogTemp, Display, TEXT("Zombie vault started: %s at %s"), *GetName(), *Window.GetName());
	return true;
}

// 启动拆板挥击，由动画通知结算木板。
bool AZombieCharacter::BreakWindowBoard(AZombieEntryWindow& Window)
{
	if (IsWindowBoardStrikeActive() || !Window.HasBoards())
	{
		return true;
	}
	const FVector ToWindow = Window.GetActorLocation() - GetActorLocation();
	UAnimInstance* Anim = GetMesh()->GetAnimInstance();
	if (!Anim || !BoardStrikeMontage || ToWindow.SizeSquared2D() > FMath::Square(175.0))
	{
		return false;
	}
	SetActorRotation(FRotator(0.0, ToWindow.Rotation().Yaw, 0.0));
	if (Anim->Montage_Play(BoardStrikeMontage) <= 0.0f)
	{
		return false;
	}
	BoardStrikeWindow = &Window;
	bBoardStrikeImpactPending = true;
	FOnMontageEnded MontageEnded;
	MontageEnded.BindUObject(this, &AZombieCharacter::OnBoardStrikeMontageEnded);
	Anim->Montage_SetEndDelegate(MontageEnded, BoardStrikeMontage);
	return true;
}

void AZombieCharacter::CancelWindowBoardStrike()
{
	if (IsWindowBoardStrikeActive())
	{
		BoardStrikeWindow.Reset();
		bBoardStrikeImpactPending = false;
		StopAnimMontage(BoardStrikeMontage);
	}
}

void AZombieCharacter::CancelWindowVault()
{
	if (!bVaulting)
	{
		return;
	}
	bVaulting = false;
	StopAnimMontage(WindowVaultMontage);
	GetMesh()->SetRelativeLocation(VaultMeshOffset);
	TeleportTo(VaultStart, GetActorRotation());
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}

bool AZombieCharacter::CanLandInside(const AZombieEntryWindow& Window) const
{
	return FindVaultLanding(Window).IsSet();
}

bool AZombieCharacter::CanMelee(const APawn& Target) const
{
	if (bIsDead || !bEnteredPlayableArea || FVector::DistSquared(GetActorLocation(), Target.GetActorLocation()) > FMath::Square(MeleeRange))
	{
		return false;
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ZombieMelee), false, this);
	Query.AddIgnoredActor(&Target);
	TArray<AActor*> TargetAttachments;
	Target.GetAttachedActors(TargetAttachments, true, true);
	Query.AddIgnoredActors(TargetAttachments);
	return !GetWorld()->LineTraceTestByChannel(GetActorLocation(), Target.GetActorLocation(), ECC_Visibility, Query);
}

void AZombieCharacter::CommitWindowBoardStrike(const UAnimSequenceBase* Animation)
{
	AZombieEntryWindow* Window = BoardStrikeWindow.Get();
	if (!Window || !bBoardStrikeImpactPending || Animation != BoardStrikeMontage)
	{
		return;
	}
	bBoardStrikeImpactPending = false;
	Window->TryRemoveBoard(this);
}

void AZombieCharacter::Die()
{
	SetCanBeDamaged(false);
	// 先结束状态树任务，让窗口和翻窗胶囊在切换布娃娃前完成清理。
	if (AZombieAIController* ZombieController = Cast<AZombieAIController>(GetController()))
	{
		ZombieController->StopMovement();
		DetachFromControllerPendingDestroy();
	}
	CancelWindowBoardStrike();
	CancelWindowVault();
	StopAnimMontage();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

// 默认落点仅被玩家挡住时，尝试两侧落点。
TOptional<FVector> AZombieCharacter::FindVaultLanding(const AZombieEntryWindow& Window) const
{
	const FVector Point = Window.GetInsideLanding();
	const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const FVector ProjectionExtent(15.0, 15.0, 30.0);
	FNavLocation NavLocation;
	if (!Navigation || !Navigation->ProjectPointToNavigation(Point, NavLocation, ProjectionExtent))
	{
		UE_LOG(LogTemp, Warning, TEXT("Zombie landing point outside navigation: %s"), *Point.ToString());
		return {};
	}
	const FVector CapsuleOffset(0.0, 0.0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.0f);
	const FVector Center = Point + CapsuleOffset;
	if (IsVaultLandingClear(Center))
	{
		return Center;
	}

	const ACharacter* Player = UGameplayStatics::GetPlayerCharacter(this, 0);
	if (Player && IsVaultLandingClear(Center, Player))
	{
		const FVector Inward = (Point - Window.GetVaultStart()).GetSafeNormal2D();
		const FVector Side = FVector::CrossProduct(FVector::UpVector, Inward);
		const double Clearance = GetCapsuleComponent()->GetScaledCapsuleRadius() + Player->GetCapsuleComponent()->GetScaledCapsuleRadius() + 15.0;
		for (const double Direction : {1.0, -1.0})
		{
			const FVector SidePoint = Point + Side * Clearance * Direction;
			const FVector SideCenter = SidePoint + CapsuleOffset;
			if (Navigation->ProjectPointToNavigation(SidePoint, NavLocation, ProjectionExtent) && IsVaultLandingClear(SideCenter))
			{
				return SideCenter;
			}
		}
	}
	UE_LOG(LogTemp, Warning, TEXT("Zombie landing point blocked: %s"), *Center.ToString());
	return {};
}

bool AZombieCharacter::IsVaultLandingClear(const FVector& Center, const AActor* IgnoredActor) const
{
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	FCollisionQueryParams Query(SCENE_QUERY_STAT(ZombieVaultLanding), false, this);
	Query.AddIgnoredActor(IgnoredActor);
	return !GetWorld()->OverlapBlockingTestByProfile(Center, FQuat::Identity, Capsule->GetCollisionProfileName(),
		FCollisionShape::MakeCapsule(Capsule->GetScaledCapsuleRadius(), Capsule->GetScaledCapsuleHalfHeight()), Query);
}

void AZombieCharacter::OnBoardStrikeMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	BoardStrikeWindow.Reset();
	bBoardStrikeImpactPending = false;
}

void AZombieCharacter::OnVaultMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	bVaultInterrupted = bVaulting && bInterrupted;
}

void AZombieCharacter::SetChasing(bool bChasing)
{
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (bChasing && !WalkSpeedBeforeChase.IsSet())
	{
		WalkSpeedBeforeChase = Movement->MaxWalkSpeed;
		Movement->MaxWalkSpeed = ChaseSpeed;
	}
	else if (!bChasing && WalkSpeedBeforeChase.IsSet())
	{
		Movement->MaxWalkSpeed = WalkSpeedBeforeChase.GetValue();
		WalkSpeedBeforeChase.Reset();
	}
}

void AZombieCharacter::SetSpawnHealth(float Health)
{
	MaxHealth = Health;
}

float AZombieCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (bIsDead || !(DamageAmount > 0.0f) || !ShouldTakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser))
	{
		return 0.0f;
	}

	FHitResult Hit;
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		Hit = static_cast<const FPointDamageEvent&>(DamageEvent).HitInfo;
	}
	// 爆头先计算倍率，再按剩余生命结算实际伤害和死亡。
	const float HitDamage = Hit.BoneName == FName(TEXT("head")) ? DamageAmount * 2.0f : DamageAmount;
	const float AppliedDamage = FMath::Min(HitDamage, CurrentHealth);
	CurrentHealth -= AppliedDamage;
	const bool bKilled = CurrentHealth <= 0.0f;
	bIsDead = bKilled;
	// 伤害和死亡回调可能提前销毁僵尸，销毁记账也需要本次致死归属。
	if (bKilled && IsValid(EventInstigator))
	{
		Killer = EventInstigator->GetPawn();
	}
	Super::TakeDamage(AppliedDamage, DamageEvent, EventInstigator, DamageCauser);

	if (bKilled)
	{
		Die();
	}

	OnZombieHit(AppliedDamage, Hit, !bIsDead && !bVaulting && !IsWindowBoardStrikeActive());
	if (bKilled)
	{
		OnZombieDied();
		OnZombieDeath.Broadcast(*this);
	}
	return AppliedDamage;
}

void AZombieCharacter::TryMeleeAttack(APawn& Target)
{
	const FVector ToTarget = Target.GetActorLocation() - GetActorLocation();
	SetActorRotation(FRotator(0.0, ToTarget.Rotation().Yaw, 0.0));
	const float Time = GetWorld()->GetTimeSeconds();
	if (Time < NextMeleeAt || !CanMelee(Target))
	{
		return;
	}
	NextMeleeAt = Time + MeleeCooldown;
	PlayMeleeAnimation();
	const float AppliedDamage = UGameplayStatics::ApplyDamage(&Target, MeleeDamage, GetController(), this, nullptr);
	UE_CLOG(AppliedDamage > 0.0f, LogTemp, Display, TEXT("Zombie melee hit: %s time=%.3f distance=%.2f speed=%.2f damage=%.2f"),
		*Target.GetName(), Time, ToTarget.Size(), GetVelocity().Size(), AppliedDamage);
}

EZombieVaultResult AZombieCharacter::UpdateWindowVault(float DeltaTime)
{
	if (!bVaulting || bVaultInterrupted)
	{
		return EZombieVaultResult::Failed;
	}
	VaultElapsed += DeltaTime;
	const double TimeProgress = FMath::Clamp(VaultElapsed / VaultDuration, 0.0f, 1.0f);
	double TravelProgress = TimeProgress;
	if (TimeProgress < 1.0 && VaultRootDistance > UE_SMALL_NUMBER)
	{
		const float MontageTime = TimeProgress * WindowVaultMontage->GetPlayLength();
		const FVector RootMotion = WindowVaultMontage->ExtractRootMotionFromTrackRange(
			0.0f, MontageTime, FAnimExtractContext()).GetTranslation();
		TravelProgress = FMath::Clamp(RootMotion.Size2D() / VaultRootDistance, 0.0, 1.0);
	}
	const double LiftFraction = FMath::Clamp(FMath::Min(TravelProgress / 0.20, (1.0 - TravelProgress) / 0.19), 0.0, 1.0);
	const FVector CapsuleLift(0.0, 0.0, LiftFraction * VaultLift);
	// Keep the authored crossing centered on the sill and steer toward the free side as it lands.
	const FVector Destination = FMath::Lerp(VaultStart, VaultLanding - VaultLandingOffset, TravelProgress)
		+ VaultLandingOffset * FMath::SmoothStep(0.6, 1.0, TravelProgress) + CapsuleLift;
	if (TimeProgress >= 1.0 && !IsVaultLandingClear(Destination))
	{
		UE_LOG(LogTemp, Warning, TEXT("Zombie landing point became blocked: %s"), *Destination.ToString());
		return EZombieVaultResult::Failed;
	}

	// Ignore the player only for this airborne sweep. The landing check includes the player.
	APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	UCapsuleComponent* Capsule = GetCapsuleComponent();
	const bool bIgnorePlayerForSweep = Player && !Capsule->GetMoveIgnoreActors().Contains(Player);
	if (bIgnorePlayerForSweep)
	{
		Capsule->IgnoreActorWhenMoving(Player, true);
	}
	FHitResult Hit;
	SetActorLocation(Destination, true, &Hit);
	if (bIgnorePlayerForSweep)
	{
		Capsule->IgnoreActorWhenMoving(Player, false);
	}
	if (Hit.bBlockingHit || !GetActorLocation().Equals(Destination, 1.0))
	{
		UE_LOG(LogTemp, Warning, TEXT("Zombie vault blocked by %s at %s (%.2f)"), *GetNameSafe(Hit.GetActor()), *GetActorLocation().ToString(), TravelProgress);
		return EZombieVaultResult::Failed;
	}
	// The capsule clears the sill while the mesh follows the authored pose height.
	GetMesh()->SetRelativeLocation(VaultMeshOffset - CapsuleLift);
	if (TimeProgress < 1.0)
	{
		return EZombieVaultResult::Running;
	}

	bVaulting = false;
	bEnteredPlayableArea = true;
	GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	UE_LOG(LogTemp, Display, TEXT("Zombie vault landed: %s at %s"), *GetName(), *GetActorLocation().ToString());
	return EZombieVaultResult::Landed;
}
