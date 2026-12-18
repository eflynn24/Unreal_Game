#pragma once

#include "CoreMinimal.h"
#include "EvergreenStoryTypes.h"

class UEvergreenCampaignSave;

class EVERGREENVENTURES_API FEvergreenStoryRules
{
public:
 static EEvergreenStoryMission Mission(const UEvergreenCampaignSave* Save);
 static FString Title(EEvergreenStoryMission Mission);
 static FString Objective(const UEvergreenCampaignSave* Save);
 static bool Record(UEvergreenCampaignSave* Save, FName Event);
 static TArray<FString> Choices(const UEvergreenCampaignSave* Save, FName Topic);
 static bool CanChoose(const UEvergreenCampaignSave* Save, FName Topic, int32 Choice, double Cash, FString& Reason);
 static double CashEffect(FName Topic, int32 Choice);
 static bool Choose(UEvergreenCampaignSave* Save, FName Topic, int32 Choice);
 static FString EvidenceText(FName Document);
 static bool DinerEmploysEvelyn(const UEvergreenCampaignSave* Save);
 static bool EvelynWillHelp(const UEvergreenCampaignSave* Save);
 static bool Room107Held(const UEvergreenCampaignSave* Save);
};
