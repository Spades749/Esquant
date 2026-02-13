// DissolveEffectComponent.cpp
// Esquant - Effet de dissolution quantique pilote par l'alpha de mouvement.

#include "DissolveEffectComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/MeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

UDissolveEffectComponent::UDissolveEffectComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UDissolveEffectComponent::InitializeMaterials()
{
	DynamicMaterials.Empty();

	AActor* Owner = GetOwner();
	if (!Owner) return;

	TArray<UMeshComponent*> MeshComponents;
	Owner->GetComponents<UMeshComponent>(MeshComponents);

	for (UMeshComponent* MeshComp : MeshComponents)
	{
		if (!MeshComp) continue;

		const int32 NumMaterials = MeshComp->GetNumMaterials();
		for (int32 i = 0; i < NumMaterials; ++i)
		{
			UMaterialInterface* BaseMat = MeshComp->GetMaterial(i);
			if (!BaseMat) continue;

			UMaterialInstanceDynamic* DynMat = MeshComp->CreateAndSetMaterialInstanceDynamic(i);
			if (DynMat)
			{
				DynMat->SetScalarParameterValue(DissolveParamName, 0.0f);
				DynamicMaterials.Add(DynMat);
			}
		}
	}

	UE_LOG(LogTemp, Log, TEXT("DissolveEffect [%s]: Initialized %d dynamic materials"),
		*Owner->GetName(), DynamicMaterials.Num());
}

void UDissolveEffectComponent::UpdateDissolve(float MoveAlpha)
{
	if (!bEnabled || DynamicMaterials.Num() == 0) return;

	float DissolveValue;
	if (DissolveCurve)
	{
		DissolveValue = DissolveCurve->GetFloatValue(MoveAlpha) * MaxDissolveAmount;
	}
	else
	{
		DissolveValue = GetDefaultCurveValue(MoveAlpha) * MaxDissolveAmount;
	}

	ApplyDissolveValue(DissolveValue);
}

void UDissolveEffectComponent::SetDissolveValue(float Value)
{
	ApplyDissolveValue(FMath::Clamp(Value, 0.0f, 1.0f));
}

void UDissolveEffectComponent::ResetDissolve()
{
	ApplyDissolveValue(0.0f);
}

void UDissolveEffectComponent::ApplyDissolveValue(float Value)
{
	for (UMaterialInstanceDynamic* DynMat : DynamicMaterials)
	{
		if (DynMat)
		{
			DynMat->SetScalarParameterValue(DissolveParamName, Value);
		}
	}
}

float UDissolveEffectComponent::GetDefaultCurveValue(float Alpha) const
{
	// Courbe en cloche : monte de 0->1 puis redescend de 1->0
	// Utilise smoothstep manuel : 3x^2 - 2x^3
	float T;
	if (Alpha <= 0.5f)
	{
		T = FMath::Clamp(Alpha * 2.0f, 0.0f, 1.0f);
	}
	else
	{
		T = FMath::Clamp((1.0f - Alpha) * 2.0f, 0.0f, 1.0f);
	}
	// Smoothstep polynomial
	return T * T * (3.0f - 2.0f * T);
}