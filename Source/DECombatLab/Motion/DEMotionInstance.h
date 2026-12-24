#pragma once
#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Motion/MotionPacket.h"
#include "DEMotionInstance.generated.h"

// Explicit phase and measured contact windows. No montage or notify can silently advance the damage clock.
UCLASS(Transient, NotBlueprintable)
class DECOMBATLAB_API UDEMotionInstance final : public UAnimInstance
{
    GENERATED_BODY()
public:
    void Submit(const FDEMotionPacket& Packet);
protected:
    virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
    virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;
};
