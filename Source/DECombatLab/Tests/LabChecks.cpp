#include "Misc/AutomationTest.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "CoreMinimal.h"
#include "Motion/LabData.h"
#include "Motion/TakeCatalog.h"
#include "Motion/SweptContact.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputCoreTypes.h"
#include "GameplayTagContainer.h"
#include "NativeGameplayTags.h"
#include "AbilitySystemComponent.h"
#include "GameplayTags/GameplayTagQueryParser.h"

namespace DELabTests
{
    UE_DEFINE_GAMEPLAY_TAG_STATIC(MotionAttacking,"Lab.Check.Attacking");
    UE_DEFINE_GAMEPLAY_TAG_STATIC(MotionLink,"Lab.Check.Link");
    constexpr auto Group=EAutomationTestFlags_ApplicationContextMask|EAutomationTestFlags::ProductFilter;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDEDataCheck,"Demiurge.Pipeline.PackedData",DELabTests::Group)
bool FDEDataCheck::RunTest(const FString&)
{
    Demi::LabData Data;
    if(!TestTrue(TEXT("Three versioned inputs"),Data.Open()))return false;
    TestEqual(TEXT("Moves"),int32(Data.edges.moves.size()),49);
    TestEqual(TEXT("Gaits"),int32(Data.gait.library.size()),24);
    TestTrue(TEXT("Clear direct entry"),Data.clearing.clear(Demi::Survey::Entry,Demi::Survey::Home));
    TestFalse(TEXT("No walking out"),Data.clearing.legal({21,0,0}));
    int32 Linked=0;
    for(const auto& Item:Demi::Catalog)
    {
        if(!Item.action[0])continue;
        const Demi::Track* Record=Data.edges.find(Item.action);
        if(!TestNotNull(TEXT("Action exists"),Record))return false;
        TestTrue(TEXT("Edge and action share one duration"),FMath::Abs(Record->time.length-Item.seconds)<.0001f);
        ++Linked;
    }
    TestEqual(TEXT("Bound actions"),Linked,49);
    const Demi::Track* Cut=Data.edges.find("HeroCut");
    if(!Cut)return false;
    Demi::Contact Contact;
    auto Sample=[&](float T){
        return Demi::Snapshot{Cut->at(T),{{2.6f,0,.58f},{2.6f,0,1.5f},.326f},1};
    };
    TestTrue(TEXT("Finite contact"),Demi::Sweep(Data.edges.profiles,*Cut,0,0,Cut->time.shut,Sample,Contact));
    TestTrue(TEXT("Inside active interval"),Contact.at>=Cut->time.open&&Contact.at<=Cut->time.shut);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDETagCheck,"Demiurge.Pipeline.InputAndTags",DELabTests::Group)
bool FDETagCheck::RunTest(const FString&)
{
    UInputAction* Press=NewObject<UInputAction>();
    UInputMappingContext* Bind=NewObject<UInputMappingContext>();
    Bind->MapKey(Press,EKeys::E);
    TestEqual(TEXT("Bound action"),Bind->GetMappings().Num(),1);
    Bind->UnmapKey(Press,EKeys::E);
    TestEqual(TEXT("Unbound action"),Bind->GetMappings().Num(),0);
    UAbilitySystemComponent* ASC=NewObject<UAbilitySystemComponent>();
    const auto Query=FGameplayTagQueryParser::ParseQuery(TEXT("ALL(Lab.Check.Attacking, Lab.Check.Link)"));
    auto Permitted=[&](){
        FGameplayTagContainer Active;
        ASC->GetOwnedGameplayTags(Active);
        return Query.Matches(Active);
    };
    ASC->AddLooseGameplayTag(DELabTests::MotionAttacking);
    TestFalse(TEXT("Locked outside the link"),Permitted());
    ASC->AddLooseGameplayTag(DELabTests::MotionLink);
    TestTrue(TEXT("Link opens"),Permitted());
    ASC->RemoveLooseGameplayTag(DELabTests::MotionAttacking);
    TestFalse(TEXT("No stale link"),Permitted());
    ASC->RemoveLooseGameplayTag(DELabTests::MotionLink);
    return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDEPerformanceCheck,"Demiurge.Content.Performances",DELabTests::Group)
bool FDEPerformanceCheck::RunTest(const FString&)
{
    TMap<FString,USkeletalMesh*> Rigs;
    for(FString Name:{FString(TEXT("Traveler")),FString(TEXT("Warden")),FString(TEXT("Greywatch"))})
    {
        FString Path=TEXT("/Game/Elder/Actors/")+Name+TEXT("/SK_")+Name;
        USkeletalMesh* Rig=LoadObject<USkeletalMesh>(nullptr,*Path);
        if(!TestNotNull(*Path,Rig))return false;
        Rigs.Add(Name,Rig);
        const auto& Ref=Rig->GetRefSkeleton();
        TestTrue(TEXT("One visible root"),Ref.GetNum()>=35);
        if(Name==TEXT("Greywatch"))TestTrue(TEXT("Jaw marker"),Ref.FindBoneIndex(TEXT("Fang"))!=INDEX_NONE);
        else TestTrue(TEXT("Drape deformation"),Ref.FindBoneIndex(TEXT("Drape_C6"))!=INDEX_NONE);
    }
    for(const auto& Item:Demi::Catalog)
    {
        FString Path=UTF8_TO_TCHAR(Item.source);
        UAnimSequence* Clip=LoadObject<UAnimSequence>(nullptr,*Path);
        if(!TestNotNull(*Path,Clip))return false;
        TestTrue(*Path,Clip->GetSkeleton()==Rigs.FindChecked(UTF8_TO_TCHAR(Item.actor))->GetSkeleton());
        TestTrue(TEXT("Duration accommodates integer frame rounding"),FMath::Abs(Clip->GetPlayLength()-Item.seconds)<.0043f);
    }
    return true;
}
#endif
