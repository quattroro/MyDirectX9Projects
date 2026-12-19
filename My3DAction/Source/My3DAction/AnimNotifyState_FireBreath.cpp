// Fill out your copyright notice in the Description page of Project Settings.


#include "AnimNotifyState_FireBreath.h"
#include "FireBreathComponent.h"
#include "Components/SkeletalMeshComponent.h"

static UFireBreathComponent* FindFireBreath(const USkeletalMeshComponent* MeshComp)
{
    const AActor* Owner = MeshComp ? MeshComp->GetOwner() : nullptr;
    return Owner ? Owner->FindComponentByClass<UFireBreathComponent>() : nullptr;
}

void UAnimNotifyState_FireBreath::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float
    TotalDuration, const FAnimNotifyEventReference& EventReference)
{
    Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
    if (UFireBreathComponent* Fire = FindFireBreath(MeshComp))
    {
        Fire->StartBreath();
    }
}

// 몽타주가 중간에 끊겨도(사망, 피격 등) 엔진이 NotifyEnd를 호출해 준다.
void UAnimNotifyState_FireBreath::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const
    FAnimNotifyEventReference& EventReference)
{
    Super::NotifyEnd(MeshComp, Animation, EventReference);
    if (UFireBreathComponent* Fire = FindFireBreath(MeshComp))
    {
        Fire->StopBreath();
    }
}
