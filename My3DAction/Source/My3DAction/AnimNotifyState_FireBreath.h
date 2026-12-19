#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "AnimNotifyState_FireBreath.generated.h"

// 구간 시작/끝에 몬스터의 UFireBreathComponent를 켜고 끄기만 하는 얇은 트리거.
UCLASS(meta = (DisplayName = "Fire Breath"))
class MY3DACTION_API UAnimNotifyState_FireBreath : public UAnimNotifyState
{
    GENERATED_BODY()

public:
    virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const
        FAnimNotifyEventReference& EventReference) override;
    virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference&
        EventReference) override;
    virtual FString GetNotifyName_Implementation() const override { return TEXT("Fire Breath"); }
};