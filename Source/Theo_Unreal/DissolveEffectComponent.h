// DissolveEffectComponent.h
// Esquant - Composant d'effet de dissolution quantique.
// Pilote le parametre DissolveAmount sur les materiaux dynamiques du mesh.
// S'attache au joueur ET au clone (reutilisable).

#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Curves/CurveFloat.h"
#include "DissolveEffectComponent.generated.h"

class UMaterialInstanceDynamic;

UCLASS(ClassGroup = (Puzzle), meta = (BlueprintSpawnableComponent))
class THEO_UNREAL_API UDissolveEffectComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UDissolveEffectComponent();

	// --- Config ---

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dissolve|Config")
	FName DissolveParamName = TEXT("DissolveAmount");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dissolve|Config")
	TObjectPtr<UCurveFloat> DissolveCurve;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dissolve|Config",
			  meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float MaxDissolveAmount = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dissolve|Config")
	bool bEnabled = true;

	// --- API ---

	UFUNCTION(BlueprintCallable, Category = "Dissolve")
	void InitializeMaterials();

	UFUNCTION(BlueprintCallable, Category = "Dissolve")
	void UpdateDissolve(float MoveAlpha);

	UFUNCTION(BlueprintCallable, Category = "Dissolve")
	void SetDissolveValue(float Value);

	UFUNCTION(BlueprintCallable, Category = "Dissolve")
	void ResetDissolve();

	UFUNCTION(BlueprintPure, Category = "Dissolve")
	bool IsInitialized() const { return DynamicMaterials.Num() > 0; }

private:
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicMaterials;

	void ApplyDissolveValue(float Value);
	float GetDefaultCurveValue(float Alpha) const;
};