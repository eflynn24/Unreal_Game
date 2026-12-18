#pragma once

#include "CoreMinimal.h"
#include "EvergreenStoryTypes.generated.h"

UENUM()
enum class EEvergreenStoryMission : uint8
{
 Homecoming, Management, Sophie, Call, Envelope, Roads, Evelyn, Claire, Records,
 Adrian, Revelation, DinerFuture, Interviews, Progress, Article, Testimony, OpenQuestions
};

// Append fields with migration-safe defaults. Decisions use INDEX_NONE until made.
USTRUCT()
struct EVERGREENVENTURES_API FEvergreenStoryProgress
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) int32 Version = 1;
 UPROPERTY(SaveGame) bool bEnvelopeReceived = false;
 UPROPERTY(SaveGame) bool bDroveIntoTown = false;
 UPROPERTY(SaveGame) bool bEnvelopeShown = false;
 UPROPERTY(SaveGame) bool bEvelynAfterHoursInvitation = false;
 UPROPERTY(SaveGame) bool bEvelynPrivateConversation = false;
 UPROPERTY(SaveGame) int32 ClaireRequest = INDEX_NONE;
 UPROPERTY(SaveGame) bool bRegistrationFound = false;
 UPROPERTY(SaveGame) bool bStorageUnlocked = false;
 UPROPERTY(SaveGame) bool bMaintenanceFound = false;
 UPROPERTY(SaveGame) bool bPaymentsFound = false;
 UPROPERTY(SaveGame) bool bWalterQuestioned = false;
 UPROPERTY(SaveGame) int64 AdrianArrivalMinute = -1;
 UPROPERTY(SaveGame) bool bAdrianArrived = false;
 UPROPERTY(SaveGame) int32 AdrianOffer = INDEX_NONE;
 UPROPERTY(SaveGame) bool bPaymentConnectionFound = false;
 UPROPERTY(SaveGame) int32 RevelationPlan = INDEX_NONE;
 UPROPERTY(SaveGame) bool bRevelationResolved = false;
 UPROPERTY(SaveGame) int32 DinerOutcome = INDEX_NONE;
 UPROPERTY(SaveGame) double DinerEquity = 0;
 UPROPERTY(SaveGame) bool bDinerRepairsFunded = false;
 UPROPERTY(SaveGame) double EvelynBalance = -650;
 UPROPERTY(SaveGame) int32 EvelynTrust = 0;
 UPROPERTY(SaveGame) int32 WalterTrust = 0;
 UPROPERTY(SaveGame) int32 AdrianInfluence = 0;
 UPROPERTY(SaveGame) int64 LastDinerAccountingDay = -1;
 UPROPERTY(SaveGame) bool bInterviewListFound = false;
 UPROPERTY(SaveGame) bool bWalterInterviewLinked = false;
 UPROPERTY(SaveGame) int32 InvestorDecision = INDEX_NONE;
 UPROPERTY(SaveGame) double ValeProfitShare = 0;
 UPROPERTY(SaveGame) bool bCommercialPropertiesAvailable = false;
 UPROPERTY(SaveGame) bool bWarehousePurchased = false;
 UPROPERTY(SaveGame) int64 LastWarehouseAccountingDay = -1;
 UPROPERTY(SaveGame) bool bWalterAdmission = false;
 UPROPERTY(SaveGame) int32 NoahDecision = INDEX_NONE;
 UPROPERTY(SaveGame) bool bConfidentialityPaymentsFound = false;
 UPROPERTY(SaveGame) bool bArticleRequested = false;
 UPROPERTY(SaveGame) bool bSeekingStrongerEvidence = false;
 UPROPERTY(SaveGame) int32 ArticleDecision = INDEX_NONE;
 UPROPERTY(SaveGame) bool bArticleNegotiationPending = false;
 UPROPERTY(SaveGame) int32 CommercialConfidence = 100;
 UPROPERTY(SaveGame) bool bStrongerEvidenceFound = false;
 UPROPERTY(SaveGame) bool bOwnerTestimonyFound = false;
 UPROPERTY(SaveGame) bool bIndustrialFacilityAccessible = false;
 UPROPERTY(SaveGame) bool bProminentPropertiesAccessible = false;
 UPROPERTY(SaveGame) bool bEvelynHelpedWithShift = false;
 UPROPERTY(SaveGame) bool bEvelynHelpAccepted = false;
 UPROPERTY(SaveGame) int32 MealsOrdered = 0;
 UPROPERTY(SaveGame) TArray<FName> ResolvedDecisions;
};
