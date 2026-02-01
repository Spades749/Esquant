// TriggerableInterface.h
// Esquant - Interface pour les objets déclenchables (portails, portes, passerelles...)
// Implémentée par tout acteur devant réagir à l'activation d'une plaque de pression.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "TriggerableInterface.generated.h"

UINTERFACE(MinimalAPI, Blueprintable)
class UTriggerableInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Interface pour les objets qui peuvent être déclenchés par des plaques de pression.
 * Exemples : Portails (réactivation), portes (ouverture/fermeture), passerelles.
 */
class THEO_UNREAL_API ITriggerableInterface
{
	GENERATED_BODY()

public:
	/**
	 * Appelé quand l'objet est déclenché par une plaque ou un autre activateur.
	 * @param bActivated - true = activation, false = désactivation
	 * @param Instigator - l'acteur responsable du déclenchement (joueur, clone...)
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Triggerable")
	void OnTriggered(bool bActivated, AActor* Instigator);
};
