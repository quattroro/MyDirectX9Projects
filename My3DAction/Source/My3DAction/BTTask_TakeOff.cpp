// Fill out your copyright notice in the Description page of Project Settings.


#include "BTTask_TakeOff.h"

#include "AIController.h"
#include "NavigationSystem.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "Monster_Usurper.h"

UBTTask_TakeOff::UBTTask_TakeOff()
{
    TakeOffStep = 0;
}


void UBTTask_TakeOff::InitializeFromAsset(UBehaviorTree& Asset)
{

}

EBTNodeResult::Type UBTTask_TakeOff::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
    AAIController* AIController = OwnerComp.GetAIOwner();
    // 일단 움직임을 멈춘다.
    AIController->StopMovement();

    AMonster_Usurper* Monster = Cast<AMonster_Usurper>(AIController->GetPawn());
    UAnimInstance* AnimInstance = (Monster) ? Monster->GetMesh()->GetAnimInstance() : nullptr;

    if (AnimInstance == nullptr)
        return;

    Monster->BeginFlying();

    bMontagePlayStarted = (AnimInstance->Montage_Play(RoarMontage, 1.0) > 0.f);



    return EBTNodeResult::InProgress;
}


void UBTTask_TakeOff::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{

}


EBTNodeResult::Type UBTTask_TakeOff::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{

    return Super::AbortTask(OwnerComp, NodeMemory);
}