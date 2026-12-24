#pragma once
class UWorld;
namespace DEStudio
{
/** Validate only this lab's loaded surfaces before capturing game or workshop frames. */
bool CheckSurfaces(UWorld* World);
}
