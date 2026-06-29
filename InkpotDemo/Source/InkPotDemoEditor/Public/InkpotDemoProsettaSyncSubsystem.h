#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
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

	// Default ingestion path: consume the Prosetta-CLI mirror under Saved/Prosetta
	// ( compiled/story.json + lines/lines.json ) written by `prosetta-sync sync`.
	UFUNCTION(CallInEditor, Category = "Prosetta")
	bool SyncFromCli();

	UFUNCTION(CallInEditor, Category = "Prosetta")
	bool ValidateProjectedEventHandlers();

private:
	static FString GetProjectionRoot();
	static FString GetCompiledStoryPath();
	static FString GetDebugSourcePath();
	static FString GetEventHandlersPath();
	static FString GetProjectionManifestPath();

	// Prosetta-CLI mirror layout ( distinct from the Desktop projection paths above ).
	static FString GetCliCompiledStoryPath();
	static FString GetCliLinesPath();

	static FString GetStoryAssetPackagePath();
	static FString GetStoryAssetObjectPath();
	static FName GetStoryAssetName();

	static UInkpotStoryAsset* LoadOrCreateStoryAsset(bool& bOutCreated);
	static void BroadcastStoryAssetUpdated(UInkpotStoryAsset* StoryAsset);
	static FString NormalizeObjectPath(const FString& ObjectPath);

	bool UpdateStoryAssetFromProjection(FMessageLog& MessageLog);
	bool UpdateStoryAssetFromCli(FMessageLog& MessageLog);
	bool ValidateEventHandlerPayload(FMessageLog& MessageLog);

	// Transform the CLI's lines/lines.json ( array of full line rows, each carrying a
	// database `id` and a short `lineId` ) into the plugin's keyed-object sidecar form,
	// keyed by `lineId`. Returns the serialized sidecar JSON, or empty on failure.
	static FString BuildSidecarFromCliLines(const FString& InLinesJson, int32& OutLineCount);
};
