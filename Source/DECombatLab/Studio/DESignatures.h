#pragma once
#include "Studio/DELightPaint.h"

// Tints are linear. The pyre and metal shaders add light, the translucent
// underpainting holds chroma in a sunlit clearing. The three layers share
// one palette from anticipation to the final contact.
namespace DEPaint
{
struct Signature
{
    Tint edge,base,hot;
    float span,power,thread,density;
};
inline Signature Stroke(Demi::Action move,int pass=0)
{
    using Demi::Action;
    const Tint Pearl(.904f,.974f,1),Bone(1,.764f,.392f);
    const Tint Rust(.132f,.019f,.003f),Plum(.075f,.009f,.134f);
    const Tint Soot(.025f,.009f,.008f),Navy(.007f,.032f,.093f);
    const Tint Gold(1,.471f,.037f),Frost(.124f,.614f,1);
    const bool Second=pass>0;
    switch(move)
    {
    // The short cuts remain close to naked, cool steel. Long arcs carry
    // coloured metal vapour, kept inside the weapon's physical reach.
    case Action::HeroCut: return {Tint(.329f,.69f,.907f),Navy,Pearl,.332f,.823f,.022f,.44f};
    case Action::HeroReturn:return {Tint(.598f,.674f,.983f),Navy,Pearl,.293f,.806f,.021f,.41f};
    case Action::HeroCharge:return {Gold,Rust,Tint(1,.858f,.476f),.31f,.87f,.027f,.58f};
    case Action::HeroHeroicLeap:return {Tint(.07f,.458f,1),Navy,Tint(.886f,.94f,1),.4f,.82f,.024f,.59f};
    case Action::HeroCrosscut:return {Second?Tint(.062f,.69f,1):Tint(.14f,.122f,1),
        Second?Navy:Plum,Second?Tint(.368f,.931f,1):Tint(.584f,.58f,1),.459f,.977f,.031f,.805f};
    case Action::HeroReapingCircle:return {Tint(.008f,.834f,.628f),Tint(.006f,.088f,.069f),Tint(.538f,1,.943f),.582f,.946f,.039f,.761f};
    case Action::HeroExecutioner:return {Tint(1,.0022f,.0082f),Tint(.227f,.001f,.009f),Tint(1,.138f,.103f),.647f,1.f,.052f,.95f};
    case Action::HeroPummel:return {Tint(1,.315f,.024f),Rust,Tint(1,.878f,.507f),.28f,.7f,.021f,.43f};
    case Action::HeroStormHammer:return {Tint(.144f,.224f,1),Navy,Tint(.47f,.85f,1),.31f,.83f,.028f,.61f};
    case Action::HeroChainHook:return {Tint(.502f,.836f,.97f),Soot,Tint(1,.69f,.267f),.29f,.68f,.024f,.57f};
    case Action::HeroBrace:return {Frost,Navy,Pearl,.41f,.986f,.041f,.64f};
    // Sentry and echoes retain iron. The giant weaves briar violet, bone
    // and fire through individual axe phases.
    case Action::GuardReap:return {Tint(1,.482f,.103f),Rust,Bone,.445f,.819f,.035f,.47f};
    case Action::GuardToll:return {Tint(1,.681f,.434f),Soot,Pearl,.402f,.803f,.042f,.56f};
    case Action::HartReap:return {Tint(.955f,.271f,.04f),Rust,Bone,.522f,.876f,.044f,.64f};
    case Action::HartToll:return {Tint(.663f,.349f,1),Plum,Tint(.921f,.813f,1),.48f,.864f,.039f,.68f};
    case Action::HartLowSweep:return {Tint(1,.067f,.006f),Rust,Tint(1,.316f,.02f),.646f,.939f,.052f,.82f};
    case Action::HartTwinFang:return {Second?Tint(.891f,.056f,.399f):Tint(1,.251f,.011f),Second?Plum:Rust,
        Second?Tint(1,.483f,.687f):Bone,.466f,.924f,.039f,.704f};
    case Action::HartRakingDash:return {Tint(.987f,.041f,.072f),Rust,Tint(1,.511f,.352f),.569f,.932f,.049f,.664f};
    case Action::HartThornWheel:return {Tint(.522f,.09f,.958f),Plum,Tint(.938f,.476f,1),.499f,.898f,.04f,.784f};
    case Action::HartIronBeak:return {Tint(.972f,.552f,.047f),Soot,Bone,.397f,.936f,.043f,.706f};
    case Action::HartAntlerRise:return {Tint(.472f,.946f,.631f),Tint(.045f,.114f,.069f),Pearl,.572f,.946f,.044f,.734f};
    case Action::HartJudgement:return {Tint(1,.015f,.126f),Plum,Tint(1,.55f,.712f),.46f,.77f,.029f,.49f};
    case Action::HartHartCharge:return {Tint(.92f,.229f,.013f),Rust,Bone,.46f,.77f,.029f,.49f};
    case Action::HartStormRift:return {Frost,Navy,Pearl,.46f,.77f,.029f,.49f};
    default:return {Tint(1,.292f,.034f),Soot,Bone,.334f,.703f,.032f,.44f};
    }
}
}
