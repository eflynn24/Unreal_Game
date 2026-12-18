#include "EvergreenStoryRules.h"
#include "EvergreenCampaignSave.h"

EEvergreenStoryMission FEvergreenStoryRules::Mission(const UEvergreenCampaignSave* S)
{
 if (!S) return EEvergreenStoryMission::Homecoming;
 const auto& P=S->Story;
 if (!S->bWalterHandoverComplete && !S->bTutorialCompleted) return EEvergreenStoryMission::Homecoming;
 if (!S->bFinalWalterConversationComplete && !S->bTutorialCompleted) return EEvergreenStoryMission::Management;
 if (!S->bSophieAccommodationChoiceMade) return EEvergreenStoryMission::Sophie;
 if (!S->bClaireCallCompleted) return EEvergreenStoryMission::Call;
 if (!P.bEnvelopeReceived) return EEvergreenStoryMission::Envelope;
 if (!P.bDroveIntoTown) return EEvergreenStoryMission::Roads;
 if (!S->bSpokeEvelynAtCounter || !P.bEnvelopeShown) return EEvergreenStoryMission::Evelyn;
 if (P.ClaireRequest==INDEX_NONE) return EEvergreenStoryMission::Claire;
 if (!P.bWalterQuestioned) return EEvergreenStoryMission::Records;
 if (P.AdrianOffer==INDEX_NONE) return EEvergreenStoryMission::Adrian;
 if (!P.bRevelationResolved) return EEvergreenStoryMission::Revelation;
 if (P.DinerOutcome==INDEX_NONE) return EEvergreenStoryMission::DinerFuture;
 if (!P.bWalterInterviewLinked) return EEvergreenStoryMission::Interviews;
 if (P.InvestorDecision==INDEX_NONE || !P.bWalterAdmission || P.NoahDecision==INDEX_NONE || !P.bConfidentialityPaymentsFound) return EEvergreenStoryMission::Progress;
 if (P.ArticleDecision==INDEX_NONE) return EEvergreenStoryMission::Article;
 if (!P.bOwnerTestimonyFound) return EEvergreenStoryMission::Testimony;
 return EEvergreenStoryMission::OpenQuestions;
}

FString FEvergreenStoryRules::Title(EEvergreenStoryMission M)
{
 static const TCHAR* Names[]={TEXT("Homecoming"),TEXT("Under New Management"),TEXT("An Old Arrangement"),TEXT("A Call From the Past"),TEXT("What They Left Behind"),TEXT("Familiar Roads"),TEXT("Someone Who Remembers"),TEXT("No Such Thing as a Stranger"),TEXT("The Guest Who Never Left"),TEXT("The Proposition"),TEXT("Unfinished Business"),TEXT("A Place at the Table"),TEXT("Names on the Record"),TEXT("The Price of Progress"),TEXT("Claire's Article"),TEXT("What They Intended to Say"),TEXT("Separate Compromises")};
 return Names[FMath::Clamp(static_cast<int32>(M),0,16)];
}

FString FEvergreenStoryRules::Objective(const UEvergreenCampaignSave* S)
{
 if (!S) return TEXT("Arrive at the motel and meet Walter outside reception.");
 const auto& P=S->Story;
 switch(Mission(S))
 {
 case EEvergreenStoryMission::Homecoming:return TEXT("Arrive at the motel and meet Walter outside reception.");
 case EEvergreenStoryMission::Management:return TEXT("Learn the motel operations, serve guests, hire employees, and review the accounts.");
 case EEvergreenStoryMission::Sophie:return TEXT("Speak with Sophie outside Room 104 and decide how to handle her accommodation.");
 case EEvergreenStoryMission::Call:return TEXT("Answer Claire's call at the reception telephone.");
 case EEvergreenStoryMission::Envelope:return TEXT("Speak to Walter outside reception and receive the envelope left by the previous owner.");
 case EEvergreenStoryMission::Roads:return TEXT("Drive your car along the marked county roads and park outside Evelyn's Diner.");
 case EEvergreenStoryMission::Evelyn:return TEXT("Meet Evelyn inside her diner, discuss the previous owner, and show her the envelope.");
 case EEvergreenStoryMission::Claire:return TEXT("Meet Claire by the window and decide how to respond to her request about Daniel Ward.");
 case EEvergreenStoryMission::Records:
  if(!P.bRegistrationFound)return TEXT("Return to the motel and inspect Daniel Ward's old guest registration at the archive desk.");
  if(!P.bMaintenanceFound)return TEXT("Use the envelope key to unlock the storage cabinet beside housekeeping. Read the Room 107 maintenance log.");
  if(!P.bPaymentsFound)return TEXT("Inspect the old financial statements beside the reception archive. Why was Room 107 still generating payments?");
  return TEXT("Question Walter about Daniel Ward, Room 107, and the unexplained payments.");
 case EEvergreenStoryMission::Adrian:return P.bAdrianArrived?TEXT("Meet Adrian Vale beside his car outside reception and consider his offer."):TEXT("Adrian arrives at 08:00 the following morning. Continue business, or rest at reception until then.");
 case EEvergreenStoryMission::Revelation:
  if(!P.bPaymentConnectionFound)return TEXT("Compare the Room 107 payments with Adrian's redevelopment documents at the archive desk.");
  if(P.RevelationPlan==INDEX_NONE)return TEXT("Decide whether to share the connection with Claire, confront Walter, investigate privately, or use it with Adrian.");
  return P.RevelationPlan==0?TEXT("Tell Claire about the payments and Northwood Property Holdings."):P.RevelationPlan==1?TEXT("Confront Walter with the financial connection."):P.RevelationPlan==3?TEXT("Speak with Adrian about the records and negotiate from a stronger position."):TEXT("Record your findings in the archive notebook.");
 case EEvergreenStoryMission::DinerFuture:return TEXT("Evelyn cannot cover her arrears and repairs. Speak with her about the acquisition offer and decide the diner's future.");
 case EEvergreenStoryMission::Interviews:return !P.bInterviewListFound?TEXT("Read the public industrial interview register at the sheriff's office."):TEXT("Compare Daniel's interview list with the archived personnel page: Walter was one of the employees he interviewed.");
 case EEvergreenStoryMission::Progress:return TEXT("Meet Adrian about investors and properties; hear Walter's admission; talk with Noah; examine the previous owner's confidentiality payments.");
 case EEvergreenStoryMission::Article:return P.bArticleRequested?TEXT("Decide whether to support Claire's article, negotiate with Adrian, withhold documents, or establish stronger evidence."):TEXT("Speak to Claire about the article she is preparing and the consequences for jobs and your businesses.");
 case EEvergreenStoryMission::Testimony:return TEXT("Read the previous owner's final correspondence at the motel. They were preparing to speak publicly.");
 default:return TEXT("The industrial facility and former residents' properties are accessible. Follow the evidence and keep managing your businesses; different people made different compromises.");
 }
}

bool FEvergreenStoryRules::Record(UEvergreenCampaignSave* S,FName E)
{
 if(!S)return false;auto& P=S->Story;
 if(E==TEXT("envelope") && S->bClaireCallCompleted && !P.bEnvelopeReceived){P.bEnvelopeReceived=true;S->bSpokeWithWalterAboutDiner=true;S->RegionalWaypoint=TEXT("diner");S->DiscoveredDocuments.AddUnique(TEXT("owners_envelope"));S->DiscoveredDocuments.AddUnique(TEXT("storage_key"));return true;}
 if(E==TEXT("town_drive") && P.bEnvelopeReceived && !P.bDroveIntoTown){P.bDroveIntoTown=true;S->VisitedTownLocations.AddUnique(TEXT("diner"));return true;}
 if(E==TEXT("show_envelope") && P.bEnvelopeReceived && !P.bEnvelopeShown){P.bEnvelopeShown=true;P.bEvelynAfterHoursInvitation=true;P.EvelynTrust+=2;return true;}
 if(E==TEXT("registration") && P.ClaireRequest!=INDEX_NONE && !P.bRegistrationFound){P.bRegistrationFound=true;S->bPreviousOwnerRecordFound=true;S->bUnfinishedBusinessActive=true;S->DiscoveredDocuments.AddUnique(TEXT("daniel_ward_registration"));return true;}
 if(E==TEXT("maintenance") && P.bRegistrationFound && P.bEnvelopeReceived && !P.bMaintenanceFound){P.bStorageUnlocked=true;P.bMaintenanceFound=true;S->DiscoveredDocuments.AddUnique(TEXT("room_107_maintenance"));return true;}
 if(E==TEXT("payments") && P.bRegistrationFound && !P.bPaymentsFound){P.bPaymentsFound=true;S->DiscoveredDocuments.AddUnique(TEXT("room_107_payments"));return true;}
 if(E==TEXT("question_walter") && P.bRegistrationFound && P.bMaintenanceFound && P.bPaymentsFound && !P.bWalterQuestioned){P.bWalterQuestioned=true;P.AdrianArrivalMinute=(S->CurrentGameMinute/1440+1)*1440+480;P.WalterTrust-=2;return true;}
 if(E==TEXT("payment_connection") && P.AdrianOffer!=INDEX_NONE && P.bWalterQuestioned && !P.bPaymentConnectionFound){P.bPaymentConnectionFound=true;S->DiscoveredDocuments.AddUnique(TEXT("northwood_payment_connection"));return true;}
 if(E==TEXT("resolve_revelation") && P.bPaymentConnectionFound && P.RevelationPlan!=INDEX_NONE && !P.bRevelationResolved){P.bRevelationResolved=true;return true;}
 if(E==TEXT("industrial_interviews") && P.DinerOutcome!=INDEX_NONE && !P.bInterviewListFound){P.bInterviewListFound=true;S->DiscoveredDocuments.AddUnique(TEXT("daniel_industrial_interviews"));return true;}
 if(E==TEXT("walter_interview") && P.bInterviewListFound && !P.bWalterInterviewLinked){P.bWalterInterviewLinked=true;S->DiscoveredDocuments.AddUnique(TEXT("walter_employee_interview"));return true;}
 if(E==TEXT("walter_admission") && P.bWalterInterviewLinked && !P.bWalterAdmission){P.bWalterAdmission=true;S->DiscoveredDocuments.AddUnique(TEXT("walter_admission"));return true;}
 if(E==TEXT("confidentiality_payments") && P.bWalterInterviewLinked && !P.bConfidentialityPaymentsFound){P.bConfidentialityPaymentsFound=true;S->DiscoveredDocuments.AddUnique(TEXT("owner_confidentiality_payments"));return true;}
 if(E==TEXT("article_request") && Mission(S)==EEvergreenStoryMission::Article && !P.bArticleRequested){P.bArticleRequested=true;return true;}
 if(E==TEXT("stronger_evidence") && P.bArticleRequested && !P.bStrongerEvidenceFound){P.bStrongerEvidenceFound=true;S->DiscoveredDocuments.AddUnique(TEXT("corroborating_employee_letters"));return true;}
 if(E==TEXT("owner_testimony") && P.ArticleDecision!=INDEX_NONE && !P.bOwnerTestimonyFound){P.bOwnerTestimonyFound=true;P.bIndustrialFacilityAccessible=true;P.bProminentPropertiesAccessible=true;S->DiscoveredDocuments.AddUnique(TEXT("owners_public_statement_draft"));return true;}
 if(E==TEXT("help_evelyn") && S->bMetEvelyn && !P.bEvelynHelpedWithShift){P.bEvelynHelpedWithShift=true;P.EvelynTrust+=4;P.EvelynBalance+=25;return true;}
 return false;
}

TArray<FString> FEvergreenStoryRules::Choices(const UEvergreenCampaignSave* S,FName T)
{
 if(T==TEXT("claire_request"))return {TEXT("Agree to search the motel's records."),TEXT("Ask what Claire is actually investigating."),TEXT("Offer help in exchange for information about the property."),TEXT("Refuse to become involved."),TEXT("Agree, but conceal whatever you discover.")};
 if(T==TEXT("adrian_offer"))return {TEXT("Accept $1,500 of Vale financing; Vale receives 15% of future commercial profits."),TEXT("Decline and keep the motel independent."),TEXT("Request the written proposal before making any commitment.")};
 if(T==TEXT("revelation"))return {TEXT("Take the evidence to Claire."),TEXT("Confront Walter."),TEXT("Investigate privately and keep the documents."),TEXT("Use the information as leverage with Adrian.")};
 if(T==TEXT("evelyn_future"))return {TEXT("Invest $1,200 for a 30% share; Evelyn keeps ownership and repairs are funded."),TEXT("Buy for $2,800; retain Evelyn as the paid manager."),TEXT("Help with $650; request no ownership."),TEXT("Buy for $900 and replace Evelyn."),TEXT("Let Adrian buy the diner."),TEXT("Decline involvement.")};
 if(T==TEXT("investors"))return {TEXT("Accept $2,000; Vale receives 20% of future commercial profits."),TEXT("Stay independent; decline Vale's investors."),TEXT("Negotiate with your evidence: $1,000 and a reduced 5% share.")};
 if(T==TEXT("noah"))return {TEXT("Encourage Noah to stay; promise to keep listening."),TEXT("Support his decision to leave town."),TEXT("Offer $75 toward his next step, without conditions.")};
 if(T==TEXT("article"))return {TEXT("Support Claire and supply the documented evidence for publication."),TEXT("Negotiate privately with Adrian."),TEXT("Withhold the documents."),S && S->Story.bStrongerEvidenceFound?TEXT("Provide the corroborated evidence and support publication."):TEXT("Establish stronger evidence first; keep the article decision open.")};
 return {};
}

double FEvergreenStoryRules::CashEffect(FName T,int32 C)
{
 if(T==TEXT("evelyn_future")){const double V[]={-1200,-2800,-650,-900,0,0};return C>=0 && C<6?V[C]:0;}
 if(T==TEXT("adrian_offer") && C==0)return 1500;
 if(T==TEXT("investors"))return C==0?2000:C==2?1000:0;
 if(T==TEXT("noah") && C==2)return -75;
 return 0;
}

bool FEvergreenStoryRules::CanChoose(const UEvergreenCampaignSave* S,FName T,int32 C,double Cash,FString& Reason)
{
 Reason.Reset();if(!S){Reason=TEXT("No active campaign.");return false;}
 if(!Choices(S,T).IsValidIndex(C)){Reason=TEXT("That response is unavailable.");return false;}
 const auto& P=S->Story;
 if(P.ResolvedDecisions.Contains(T)){Reason=TEXT("This decision is already recorded.");return false;}
 bool Allowed=false;
 if(T==TEXT("claire_request"))Allowed=P.bEnvelopeShown && S->bSpokeEvelynAtCounter;
 if(T==TEXT("adrian_offer"))Allowed=P.bWalterQuestioned && P.bAdrianArrived;
 if(T==TEXT("revelation"))Allowed=P.bPaymentConnectionFound;
 if(T==TEXT("evelyn_future"))Allowed=P.bRevelationResolved;
 if(T==TEXT("investors"))Allowed=P.bWalterInterviewLinked && (C!=2 || P.bPaymentConnectionFound);
 if(T==TEXT("noah"))Allowed=P.bWalterInterviewLinked;
 if(T==TEXT("article"))Allowed=P.bArticleRequested && Mission(S)==EEvergreenStoryMission::Article;
 if(!Allowed){Reason=TEXT("Follow the current mission before making this decision.");return false;}
 if(Cash+CashEffect(T,C)<0){Reason=TEXT("Insufficient motel funds. Continue operations and return when you can afford this choice.");return false;}
 return true;
}

bool FEvergreenStoryRules::Choose(UEvergreenCampaignSave* S,FName T,int32 C)
{
 FString Reason;if(!CanChoose(S,T,C,UE_BIG_NUMBER,Reason))return false;
 auto& P=S->Story;
 if(T==TEXT("claire_request") && C==1)return true;
 if(T==TEXT("article") && C==3 && !P.bStrongerEvidenceFound){P.bSeekingStrongerEvidence=true;S->RegionalWaypoint=TEXT("sheriff");return true;} // No decision is consumed.
 if(T==TEXT("article") && C==1 && !P.bArticleNegotiationPending){P.bArticleNegotiationPending=true;S->RegionalWaypoint=TEXT("motel");return true;}
 P.ResolvedDecisions.Add(T);
 if(T==TEXT("claire_request")){P.ClaireRequest=C;S->DinerDecision=C;S->bMetClaireAtDiner=true;S->DiscoveredDocuments.AddUnique(TEXT("claire_contact_note"));S->ClaireTrust+=C==0?8:C==2?2:C==3?-4:0;S->bInvestigationDeferred=C==3;}
 if(T==TEXT("adrian_offer")){P.AdrianOffer=C;P.ValeProfitShare=C==0?.15:0;P.AdrianInfluence+=C==0?3:C==1?-1:1;S->DiscoveredDocuments.AddUnique(TEXT("vale_development_proposal"));}
 if(T==TEXT("revelation")){P.RevelationPlan=C;if(C==0)S->ClaireTrust+=6;if(C==1)P.WalterTrust-=3;if(C==3)P.AdrianInfluence+=3;if(C==2)P.bRevelationResolved=true;}
 if(T==TEXT("evelyn_future")){P.DinerOutcome=C;P.DinerEquity=C==0?.3:C==1 || C==3?1:0;P.bDinerRepairsFunded=C<=3;P.EvelynBalance=C==0?150:C==1?750:C==2?0:C==3?250:C==4?300:-650;P.EvelynTrust+=C==0?15:C==1?10:C==2?20:C==3?-25:C==4?-12:-4;P.AdrianInfluence+=C==4?8:C<=2?-2:0;P.LastDinerAccountingDay=S->CurrentGameMinute/1440;}
 if(T==TEXT("investors")){P.InvestorDecision=C;P.ValeProfitShare=C==0?.2:C==2?.05:P.ValeProfitShare;P.bCommercialPropertiesAvailable=true;P.AdrianInfluence+=C==0?5:C==2?1:-2;}
 if(T==TEXT("noah")){P.NoahDecision=C;}
 if(T==TEXT("article")){P.ArticleDecision=C;P.bArticleNegotiationPending=false;P.CommercialConfidence=C==0?70:C==3?85:C==1?110:100;S->ClaireTrust+=C==0?15:C==3?20:C==1?-8:-12;P.AdrianInfluence+=C==1?5:C==2?2:-8;}
 return true;
}

FString FEvergreenStoryRules::EvidenceText(FName D)
{
 if(D==TEXT("owners_envelope"))return TEXT("An envelope addressed to you. The previous owner's message reads: 'If Evelyn still has the diner, show her this. Ask about the room we never closed. I should have told you myself.' A small storage key is tucked into the fold.");
 if(D==TEXT("daniel_ward_registration"))return TEXT("DANIEL WARD — Room 107. The guest registration was never formally closed. The room was removed from the available inventory; the belongings were retained.");
 if(D==TEXT("room_107_maintenance"))return TEXT("MAINTENANCE LOG — entries continued long after Daniel's disappearance. '107 — Do not clear belongings. Authorization: W. Bennett.' Several later entries repeat the same instruction.");
 if(D==TEXT("room_107_payments"))return TEXT("HISTORICAL ROOM ACCOUNT — Room 107 continued receiving payments while unavailable for reservations. The payer is Northwood Property Holdings. These are archived payments, not current guest revenue.");
 if(D==TEXT("northwood_payment_connection"))return TEXT("The Northwood Property Holdings name on the Room 107 statements matches a business listed in Vale's current redevelopment proposal. Daniel's unresolved stay and the town's present financial arrangements are connected. The documents do not establish who caused his disappearance.");
 if(D==TEXT("daniel_industrial_interviews"))return TEXT("PUBLIC INTERVIEW REGISTER — Daniel Ward interviewed former workers from the industrial facility before he disappeared. The personnel page includes Walter Bennett. Compare the dates and names before confronting him.");
 if(D==TEXT("walter_employee_interview"))return TEXT("PERSONNEL AND INTERVIEW CROSS-REFERENCE — W. Bennett is Walter Bennett, a former industrial employee. His name appears on Daniel Ward's interview list as well as the Room 107 maintenance authorization.");
 if(D==TEXT("owner_confidentiality_payments"))return TEXT("PRIVATE CORRESPONDENCE AND REMITTANCES — the previous owner received payments in exchange for keeping information confidential. A note refers to protecting local livelihoods; another warns that the arrangement was being exploited. These records implicate distinct choices by different people, not equal guilt.");
 if(D==TEXT("corroborating_employee_letters"))return TEXT("CORROBORATING LETTERS — dated worker statements independently match the interview register and remittance dates. Keep copies: these provide stronger support for reporting the documented financial arrangements without claiming to know what happened to Daniel.");
 if(D==TEXT("owners_public_statement_draft"))return TEXT("DRAFT PUBLIC STATEMENT — the previous owner was preparing to speak publicly about their own involvement. The attached access keys and property authorizations open the former industrial facility and properties of prominent former residents. Some people accepted money; some protected their families or livelihoods; others actively exploited the situation. Daniel's fate remains unresolved.");
 return FString();
}

bool FEvergreenStoryRules::DinerEmploysEvelyn(const UEvergreenCampaignSave* S)
{return S && (S->Story.DinerOutcome==INDEX_NONE || S->Story.DinerOutcome<=2 || S->Story.DinerOutcome==5);}
bool FEvergreenStoryRules::EvelynWillHelp(const UEvergreenCampaignSave* S)
{return S && S->Story.EvelynTrust>=0 && S->Story.DinerOutcome!=3;}
bool FEvergreenStoryRules::Room107Held(const UEvergreenCampaignSave* S)
{return S!=nullptr;}
