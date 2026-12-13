#include "AWeaponBase.h"
#include "MyCharacter.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Kismet/GameplayStatics.h"

AWeaponBase::AWeaponBase()
{
	PrimaryActorTick.bCanEverTick = true;

    Gun = CreateDefaultSubobject<USkeletalMeshComponent>("Gun");
    SetRootComponent(Gun);
    Gun->bCastDynamicShadow = false;

    Magazine = CreateDefaultSubobject<UStaticMeshComponent>("Magazine");
    Magazine->SetupAttachment(Gun, FName("Mag 1"));
    Magazine->bCastDynamicShadow = false;

    Stock = CreateDefaultSubobject<UStaticMeshComponent>("Stock");
    Stock->SetupAttachment(Gun, FName("Stock"));
    Stock->bCastDynamicShadow = false;

    Barrel = CreateDefaultSubobject<UStaticMeshComponent>("Barrel");
    Barrel->SetupAttachment(Gun, FName("Barrel"));
    Barrel->bCastDynamicShadow = false;

    Scope = CreateDefaultSubobject<UStaticMeshComponent>("Scope");
    Scope->SetupAttachment(Gun, FName("Lens"));
    Scope->bCastDynamicShadow = false;

    Sight = CreateDefaultSubobject<UStaticMeshComponent>("Sight");
    Sight->SetupAttachment(Gun, FName("Sight"));
    Sight->bCastDynamicShadow = false;
}

void AWeaponBase::BeginPlay()
{
	TotalAmmo = FMath::Max(0, TotalAmmo);
	MaxReserveAmmo = FMath::Max(MaxReserveAmmo, TotalAmmo);
	Super::BeginPlay();
}

void AWeaponBase::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

}

//应用换弹后子弹更新
void AWeaponBase::ApplyReload()
{
    int ReloadAmmo = FMath::Min(MagSize - CurrentAmmo, TotalAmmo);

    CurrentAmmo += ReloadAmmo;
    TotalAmmo -= ReloadAmmo;
    OnAmmoChanged.Broadcast();
}

void AWeaponBase::AddRecoil()
{
    if (AMyCharacter* OwnerChar = Cast<AMyCharacter>(GetOwner()))
    {
        float YawRecoil = FMath::RandRange(YawRecoilLeft, YawRecoilRight);

        OwnerChar->ApplyRecoil(PitchRecoil, YawRecoil);
    }
}

bool AWeaponBase::CanFire()
{
    return CurrentAmmo > 0 && !GetWorldTimerManager().IsTimerActive(FireTimerHandle) && CurrentState == EWeaponState::Idle;
}

int32 AWeaponBase::GetSupplyAmount(int32 PackSize) const
{
    return FMath::Min(PackSize, MaxReserveAmmo - TotalAmmo);
}

bool AWeaponBase::AddReserveAmmo(int32 Amount)
{
    if (Amount <= 0 || Amount > MaxReserveAmmo - TotalAmmo)
    {
        return false;
    }
    TotalAmmo += Amount;
    return true;
}

void AWeaponBase::FireOneShot()
{
    if (CurrentAmmo <= 0)
    {
        GetWorldTimerManager().ClearTimer(FireTimerHandle);
        return;
    }

    PlayFireEffects();
    SpawnCasing();
    AddRecoil();
    FireTracing();
    PlayImpactEffects(HitResult);
    CurrentAmmo--;
    OnAmmoChanged.Broadcast();
}

void AWeaponBase::FireTracing()
{
    HitResult = FHitResult();
    if (AMyCharacter* OwnerChar = Cast<AMyCharacter>(GetOwner()))
    {
        FVector Start;
        FVector Direction;
        OwnerChar->GetShotView(Start, Direction);

        //此处10000为测试用的硬编码，后续应更改为变量
        const FVector End = Start + Direction * 10000;

        //重要，如果不设置返回物理材质，命中没设置材质的物体时，不会返回材质的默认值而是返回空值，会导致函数PlayImpactEffects报错
        FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WeaponShot), false, OwnerChar);
        QueryParams.AddIgnoredActor(this);
        QueryParams.bReturnPhysicalMaterial = true;

        bool bHit = GetWorld()->LineTraceSingleByChannel(
            HitResult,
            Start,
            End,
            ECC_Visibility,
            QueryParams
        );
        if (bHit && ShotDamage > 0.0f)
        {
            // 伤害和命中特效共用本发射线结果，保留骨名及物理材质。
            UGameplayStatics::ApplyPointDamage(HitResult.GetActor(), ShotDamage, Direction, HitResult,
                OwnerChar->GetController(), this, nullptr);
        }
    }
    
}

FVector AWeaponBase::GetAimSocketLocation(AActor* WeaponActor)
{
    if (!WeaponActor)    return FVector::ZeroVector;

    USkeletalMeshComponent* MeshComp = WeaponActor->FindComponentByClass<USkeletalMeshComponent>();

    if (MeshComp) {
        return MeshComp->GetSocketLocation(FName("AimSocket"));
    }

    return FVector::ZeroVector;
}

void AWeaponBase::PlayFireEffects()
{
    PlayFireMontage();
    PlayFireSound();
    PlayMuzzleFlash();
}

//换弹开始
void AWeaponBase::WeaponReload()
{
    if (AMyCharacter* OwnerChar = Cast<AMyCharacter>(GetOwner()))
    {
        if(CurrentState == EWeaponState::Idle && TotalAmmo > 0 && CurrentAmmo < MagSize)
        { 
            CurrentState = EWeaponState::Reload;
            OwnerChar->PlayReloadMontage();
            PlayReloadMontage();
        }
    }
}

void AWeaponBase::StartWeaponFire()
{
    FireOneShot();

    GetWorldTimerManager().SetTimer(
    FireTimerHandle,//返回句柄
    this,//绑定对象
    &AWeaponBase::FireOneShot,//执行函数
    FireRate,//射速
    true//looping
    );

}

void AWeaponBase::StopWeaponFire()
{
    GetWorldTimerManager().ClearTimer(FireTimerHandle);
}
