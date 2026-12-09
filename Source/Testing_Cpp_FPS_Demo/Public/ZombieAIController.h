#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "ZombieAIController.generated.h"

class AZombieCharacter;
class AZombieEntryWindow;
class AMyCharacter;
class UAIPerceptionComponent;
class UStateTreeAIComponent;

UCLASS()
class TESTING_CPP_FPS_DEMO_API AZombieAIController : public AAIController
{
	GENERATED_BODY()

public:
	AZombieAIController();

	AZombieCharacter* GetZombie() const;
	AMyCharacter* GetPursuitTarget() const;
	FVector GetLastSeenLocation() const { return LastSeenLocation; }
	bool ShouldContinueSearch() const;
	void ClearLostTarget();
	AZombieEntryWindow* GetSelectedWindow() const { return SelectedWindow.Get(); }
	bool SelectWindow();
	void RejectSelectedWindow();
	void ResetWindowSearch();
	void ReleaseWindow();

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnTargetPerceptionUpdated(AActor* Actor, FAIStimulus Stimulus);

	UPROPERTY(VisibleAnywhere, Category = "AI")
	TObjectPtr<UStateTreeAIComponent> ZombieBrain;
	UPROPERTY(VisibleAnywhere, Category = "AI")
	TObjectPtr<UAIPerceptionComponent> SightPerception;

	TWeakObjectPtr<AMyCharacter> TargetPlayer;
	FVector LastSeenLocation = FVector::ZeroVector;
	// 丢失视野后的搜索截止时间。
	float SearchUntil = 0.0f;
	bool bTargetVisible = false;

	TWeakObjectPtr<AZombieEntryWindow> SelectedWindow;
	// 本轮选窗已失败的候选窗口。
	TSet<TWeakObjectPtr<AZombieEntryWindow>> RejectedWindows;
};
