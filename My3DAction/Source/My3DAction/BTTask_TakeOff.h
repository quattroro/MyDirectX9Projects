// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BTTask_TakeOff.generated.h"

/**
 * 
 */
UCLASS()
class MY3DACTION_API UBTTask_TakeOff : public UBTTaskNode
{
	GENERATED_BODY()
public:
    UBTTask_TakeOff();

    // 에셋 로드 시 블랙보드 키 셀렉터를 실제 블랙보드 키에 연결한다.
    virtual void InitializeFromAsset(UBehaviorTree& Asset) override;

    int TakeOffStep;

    bool bMontagePlayStarted;
protected:
    virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
    virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
    // 상위 노드가 이 태스크를 중단시킬 때 호출. 포커스/이동/몽타주/이동속도를 모두 되돌린다.
    virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;

    // 가만히 멈춰서서 울부짖고 날아오른다.
    UPROPERTY(EditAnywhere, Category = "Animation")
    UAnimMontage* RoarMontage;

    UPROPERTY(EditAnywhere, Category = "Animation")
    UAnimMontage* TakeOffMontage;

    UPROPERTY(EditAnywhere, Category = "Animation")
    UAnimMontage* LandMontage;

};
