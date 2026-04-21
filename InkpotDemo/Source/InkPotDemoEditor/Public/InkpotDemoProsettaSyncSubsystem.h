#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EditorSubsystem.h"
#include "InkpotDemoProsettaSyncSubsystem.generated.h"

class FMessageLog;
class UInkpotStoryAsset;

UCLASS()
class INKPOTDEMOEDITOR_API UInkpotDemoProsettaSyncSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()

public:
	UFUNCTION(CallInEditor, Category = "Prosetta")
	bool SyncProjectedInkData();

	UFUNCTION(CallInEditor, Category = "Prosetta")
	bool ValidateProjectedEventHandlers();

private:
	static FString GetProjectionRoot();
	static FString GetCompiledStoryPath();
	static FString GetDebugSourcePath();
	static FString GetEventHandlersPath();
	static FString GetProjectionManifestPath();

	static FString GetStoryAssetPackagePath();
	static FString GetStoryAssetObjectPath();
	static FName GetStoryAssetName();

	static UInkpotStoryAsset* LoadOrCreateStoryAsset(bool& bOutCreated);
	static void BroadcastStoryAssetUpdated(UInkpotStoryAsset* StoryAsset);
	static FString NormalizeObjectPath(const FString& ObjectPath);

	bool UpdateStoryAssetFromProjection(FMessageLog& MessageLog);
	bool ValidateEventHandlerPayload(FMessageLog& MessageLog);
};
