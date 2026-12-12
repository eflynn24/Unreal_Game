#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EvergreenCampaignSave.h"
#include "EvergreenBusinessSubsystem.generated.h"

UCLASS(BlueprintType)
class EVERGREENVENTURES_API UEvergreenBusinessSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category="Campaign|Save")
	bool SaveCampaign();

	UFUNCTION(BlueprintCallable, Category="Campaign|Save")
	bool LoadCampaign();

	UFUNCTION(BlueprintPure, Category="Campaign|Save")
	UEvergreenCampaignSave* GetCampaignState() const { return CampaignState; }

	UFUNCTION(BlueprintCallable, Category="Business")
	bool RegisterBusiness(const FBusinessPersistentRecord& Record);

	UFUNCTION(BlueprintPure, Category="Business")
	bool FindBusiness(FName BusinessId, FBusinessPersistentRecord& Record) const;

private:
	static const FString CampaignSlotName;
	UPROPERTY(Transient)
	TObjectPtr<UEvergreenCampaignSave> CampaignState;
};
