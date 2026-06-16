#include "InkpotDemoProsettaSyncSubsystem.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Asset/InkpotStoryAsset.h"
#include "Components/ActorComponent.h"
#include "Editor.h"
#include "EditorFramework/AssetImportData.h"
#include "ImportPipeline/InkpotImportPipelineLibrary.h"
#include "Logging/MessageLog.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "ScopedTransaction.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "Subsystems/ImportSubsystem.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "EngineUtils.h"

DEFINE_LOG_CATEGORY_STATIC(LogInkpotDemoProsettaSync, Log, All);

namespace InkpotDemoProsetta
{
	static const TCHAR* MessageLogName = TEXT("ProsettaProjection");
	static const TCHAR* ProjectionFolderName = TEXT("Prosetta");
	static const TCHAR* StoryAssetPackagePath = TEXT("/Game/InkpotDemo/Stories/ProsettaStory");
	static const TCHAR* StoryAssetObjectPath = TEXT("/Game/InkpotDemo/Stories/ProsettaStory.ProsettaStory");
	static const TCHAR* StoryAssetName = TEXT("ProsettaStory");

	FString CombineProjectionPath(const FString& RelativePath)
	{
		return FPaths::Combine(
			FPaths::ProjectSavedDir(),
			ProjectionFolderName,
			RelativePath);
	}

	FString GetJsonStringField(
		const TSharedPtr<FJsonObject>& Object,
		const TCHAR* FieldName)
	{
		FString Value;
		return (Object.IsValid() && Object->TryGetStringField(FieldName, Value))
			? Value
			: FString();
	}

	AActor* ResolveActorByPath(UWorld* World, const FString& ActorPath)
	{
		if (!World || ActorPath.IsEmpty())
		{
			return nullptr;
		}

		const FString NormalizedPath = ActorPath.Replace(TEXT("\\"), TEXT("/"));

		for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
		{
			AActor* Actor = *ActorIt;
			if (!IsValid(Actor))
			{
				continue;
			}

			if (Actor->GetPathName().Replace(TEXT("\\"), TEXT("/")) == NormalizedPath)
			{
				return Actor;
			}
		}

		return nullptr;
	}

	AActor* ResolveActorByGuid(UWorld* World, const FString& ActorGuidString)
	{
		if (!World || ActorGuidString.IsEmpty())
		{
			return nullptr;
		}

		FGuid ParsedGuid;
		if (!FGuid::Parse(ActorGuidString, ParsedGuid))
		{
			return nullptr;
		}

		for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
		{
			AActor* Actor = *ActorIt;
			if (!IsValid(Actor))
			{
				continue;
			}

			if (Actor->GetActorGuid() == ParsedGuid)
			{
				return Actor;
			}
		}

		return nullptr;
	}

	UActorComponent* ResolveComponent(
		AActor* Actor,
		const FString& ComponentName)
	{
		if (!IsValid(Actor) || ComponentName.IsEmpty())
		{
			return nullptr;
		}

		for (UActorComponent* Component : Actor->GetComponents())
		{
			if (IsValid(Component) && Component->GetName() == ComponentName)
			{
				return Component;
			}
		}

		return nullptr;
	}

	bool HasDelegateProperty(UObject* TargetObject, const FString& DelegateName)
	{
		if (!IsValid(TargetObject) || DelegateName.IsEmpty())
		{
			return false;
		}

		FProperty* Property =
			FindFProperty<FProperty>(TargetObject->GetClass(), *DelegateName);
		return Property != nullptr &&
			(Property->IsA<FDelegateProperty>() ||
			 Property->IsA<FMulticastDelegateProperty>());
	}
}

bool UInkpotDemoProsettaSyncSubsystem::SyncProjectedInkData()
{
	FMessageLog MessageLog(InkpotDemoProsetta::MessageLogName);
	MessageLog.NewPage(
		FText::FromString(TEXT("Sync Prosetta projection into InkpotDemo")));

	const bool bStoryUpdated = UpdateStoryAssetFromProjection(MessageLog);
	const bool bBindingsValidated = ValidateEventHandlerPayload(MessageLog);

	if (bStoryUpdated)
	{
		MessageLog.Info(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"StoryUpdatedMessage",
				"Updated {0} from compiled Prosetta JSON."),
			FText::FromString(GetStoryAssetObjectPath())));
	}

	if (FPaths::FileExists(GetProjectionManifestPath()))
	{
		MessageLog.Info(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"ProjectionManifestPresent",
				"Projection manifest available at {0}."),
			FText::FromString(GetProjectionManifestPath())));
	}

	MessageLog.Open(bStoryUpdated ? EMessageSeverity::Info : EMessageSeverity::Error);
	return bStoryUpdated && bBindingsValidated;
}

bool UInkpotDemoProsettaSyncSubsystem::SyncFromCli()
{
	FMessageLog MessageLog(InkpotDemoProsetta::MessageLogName);
	MessageLog.NewPage(
		FText::FromString(TEXT("Sync Prosetta CLI mirror into InkpotDemo")));

	const bool bStoryUpdated = UpdateStoryAssetFromCli(MessageLog);

	if (bStoryUpdated)
	{
		MessageLog.Info(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"CliStoryUpdatedMessage",
				"Updated {0} from the Prosetta-CLI mirror."),
			FText::FromString(GetStoryAssetObjectPath())));
	}

	MessageLog.Open(bStoryUpdated ? EMessageSeverity::Info : EMessageSeverity::Error);
	return bStoryUpdated;
}

bool UInkpotDemoProsettaSyncSubsystem::ValidateProjectedEventHandlers()
{
	FMessageLog MessageLog(InkpotDemoProsetta::MessageLogName);
	MessageLog.NewPage(
		FText::FromString(TEXT("Validate projected Prosetta event handlers")));
	const bool bValidated = ValidateEventHandlerPayload(MessageLog);
	MessageLog.Open(bValidated ? EMessageSeverity::Info : EMessageSeverity::Warning);
	return bValidated;
}

FString UInkpotDemoProsettaSyncSubsystem::GetProjectionRoot()
{
	return FPaths::Combine(FPaths::ProjectSavedDir(), InkpotDemoProsetta::ProjectionFolderName);
}

FString UInkpotDemoProsettaSyncSubsystem::GetCompiledStoryPath()
{
	return InkpotDemoProsetta::CombineProjectionPath(TEXT("Ink/compiled-story.json"));
}

FString UInkpotDemoProsettaSyncSubsystem::GetDebugSourcePath()
{
	return InkpotDemoProsetta::CombineProjectionPath(TEXT("Debug/concatenated-source.ink"));
}

FString UInkpotDemoProsettaSyncSubsystem::GetEventHandlersPath()
{
	return InkpotDemoProsetta::CombineProjectionPath(TEXT("Events/event-handlers.json"));
}

FString UInkpotDemoProsettaSyncSubsystem::GetProjectionManifestPath()
{
	return InkpotDemoProsetta::CombineProjectionPath(TEXT("Manifest/projection-manifest.json"));
}

FString UInkpotDemoProsettaSyncSubsystem::GetCliCompiledStoryPath()
{
	return InkpotDemoProsetta::CombineProjectionPath(TEXT("compiled/story.json"));
}

FString UInkpotDemoProsettaSyncSubsystem::GetCliLinesPath()
{
	return InkpotDemoProsetta::CombineProjectionPath(TEXT("lines/lines.json"));
}

FString UInkpotDemoProsettaSyncSubsystem::GetStoryAssetPackagePath()
{
	return InkpotDemoProsetta::StoryAssetPackagePath;
}

FString UInkpotDemoProsettaSyncSubsystem::GetStoryAssetObjectPath()
{
	return InkpotDemoProsetta::StoryAssetObjectPath;
}

FName UInkpotDemoProsettaSyncSubsystem::GetStoryAssetName()
{
	return FName(InkpotDemoProsetta::StoryAssetName);
}

UInkpotStoryAsset* UInkpotDemoProsettaSyncSubsystem::LoadOrCreateStoryAsset(
	bool& bOutCreated)
{
	bOutCreated = false;

	if (UInkpotStoryAsset* ExistingAsset =
			LoadObject<UInkpotStoryAsset>(nullptr, *GetStoryAssetObjectPath()))
	{
		return ExistingAsset;
	}

	UPackage* Package = CreatePackage(*GetStoryAssetPackagePath());
	if (!IsValid(Package))
	{
		return nullptr;
	}

	Package->FullyLoad();

	UInkpotStoryAsset* StoryAsset = NewObject<UInkpotStoryAsset>(
		Package,
		UInkpotStoryAsset::StaticClass(),
		GetStoryAssetName(),
		RF_Public | RF_Standalone);

	if (!IsValid(StoryAsset))
	{
		return nullptr;
	}

	FAssetRegistryModule::AssetCreated(StoryAsset);
	Package->MarkPackageDirty();
	bOutCreated = true;
	return StoryAsset;
}

void UInkpotDemoProsettaSyncSubsystem::BroadcastStoryAssetUpdated(
	UInkpotStoryAsset* StoryAsset)
{
	if (!GEditor || !IsValid(StoryAsset))
	{
		return;
	}

	if (UImportSubsystem* ImportSubsystem =
			GEditor->GetEditorSubsystem<UImportSubsystem>())
	{
		ImportSubsystem->BroadcastAssetPostImport(nullptr, StoryAsset);
	}
}

FString UInkpotDemoProsettaSyncSubsystem::NormalizeObjectPath(
	const FString& ObjectPath)
{
	return ObjectPath.Replace(TEXT("\\"), TEXT("/"));
}

bool UInkpotDemoProsettaSyncSubsystem::UpdateStoryAssetFromProjection(
	FMessageLog& MessageLog)
{
	FString CompiledStoryJson;
	if (!FFileHelper::LoadFileToString(CompiledStoryJson, *GetCompiledStoryPath()))
	{
		MessageLog.Error(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"MissingCompiledStory",
				"Compiled story projection not found at {0}."),
			FText::FromString(GetCompiledStoryPath())));
		return false;
	}

	if (CompiledStoryJson.TrimStartAndEnd().IsEmpty())
	{
		MessageLog.Error(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"EmptyCompiledStory",
				"Compiled story projection at {0} is empty."),
			FText::FromString(GetCompiledStoryPath())));
		return false;
	}

	FString DebugSource;
	const bool bHasDebugSource =
		FFileHelper::LoadFileToString(DebugSource, *GetDebugSourcePath());

	bool bCreatedAsset = false;
	UInkpotStoryAsset* StoryAsset = LoadOrCreateStoryAsset(bCreatedAsset);
	if (!IsValid(StoryAsset))
	{
		MessageLog.Error(FText::FromString(
			TEXT("Failed to load or create /Game/InkpotDemo/Stories/ProsettaStory.")));
		return false;
	}

	const FScopedTransaction Transaction(
		NSLOCTEXT(
			"InkpotDemoProsettaSync",
			"UpdateProjectedStoryTransaction",
			"Update projected Prosetta story"));

	StoryAsset->Modify();
	StoryAsset->SetCompiledJSON(CompiledStoryJson);

	if (bHasDebugSource)
	{
		StoryAsset->SetSource(DebugSource);
	}
	else
	{
		MessageLog.Warning(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"DebugSourceMissing",
				"Debug source sidecar was not found at {0}; leaving the existing source string unchanged."),
			FText::FromString(GetDebugSourcePath())));
	}

#if WITH_EDITORONLY_DATA
	StoryAsset->UpdateAssetInfo(GetCompiledStoryPath());
#endif

	bool bTagsGenerated = false;
	UInkpotImportPipelineLibrary::GenerateTAGs(StoryAsset, bTagsGenerated);
	if (!bTagsGenerated)
	{
		MessageLog.Warning(FText::FromString(
			TEXT("Gameplay tag regeneration did not complete cleanly for the projected story asset.")));
	}

	StoryAsset->MarkPackageDirty();
	StoryAsset->PostEditChange();
	StoryAsset->GetOutermost()->MarkPackageDirty();

	BroadcastStoryAssetUpdated(StoryAsset);

	if (bCreatedAsset)
	{
		MessageLog.Info(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"CreatedStoryAsset",
				"Created the designated projected story asset at {0}."),
			FText::FromString(GetStoryAssetObjectPath())));
	}

	return true;
}

FString UInkpotDemoProsettaSyncSubsystem::BuildSidecarFromCliLines(
	const FString& InLinesJson,
	int32& OutLineCount)
{
	OutLineCount = 0;

	TSharedPtr<FJsonObject> RootObject;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(InLinesJson);
	if (!FJsonSerializer::Deserialize(Reader, RootObject) || !RootObject.IsValid())
	{
		return FString();
	}

	const TArray<TSharedPtr<FJsonValue>>* LineValues = nullptr;
	if (!RootObject->TryGetArrayField(TEXT("lines"), LineValues) || !LineValues)
	{
		return FString();
	}

	// Build the plugin's keyed-object sidecar form: { version, projectId, lines: { <lineId>: {...} } }.
	const TSharedRef<FJsonObject> SidecarRoot = MakeShared<FJsonObject>();
	SidecarRoot->SetNumberField(TEXT("version"), 1);

	double ProjectId = 0.0;
	if (RootObject->TryGetNumberField(TEXT("projectId"), ProjectId))
	{
		SidecarRoot->SetNumberField(TEXT("projectId"), ProjectId);
	}

	const TSharedRef<FJsonObject> LinesMap = MakeShared<FJsonObject>();

	for (const TSharedPtr<FJsonValue>& LineValue : *LineValues)
	{
		const TSharedPtr<FJsonObject> LineObject =
			LineValue.IsValid() ? LineValue->AsObject() : nullptr;
		if (!LineObject.IsValid())
		{
			continue;
		}

		// The CLI carries both a database `id` and the short `lineId` the <prosetta>
		// tags reference. Key by `lineId`, falling back to `id` only when absent.
		FString LineId;
		if (!LineObject->TryGetStringField(TEXT("lineId"), LineId) || LineId.IsEmpty())
		{
			LineObject->TryGetStringField(TEXT("id"), LineId);
		}
		if (LineId.IsEmpty())
		{
			continue;
		}

		const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();

		FString StringValue;
		if (LineObject->TryGetStringField(TEXT("string"), StringValue))
		{
			Entry->SetStringField(TEXT("string"), StringValue);
		}

		FString KindValue;
		if (LineObject->TryGetStringField(TEXT("kind"), KindValue))
		{
			Entry->SetStringField(TEXT("kind"), KindValue);
		}

		// The plugin reads either `speaker` or `speakerShortname`; emit `speaker`.
		FString SpeakerValue;
		if (LineObject->TryGetStringField(TEXT("speaker"), SpeakerValue) ||
			LineObject->TryGetStringField(TEXT("speakerShortname"), SpeakerValue))
		{
			if (!SpeakerValue.IsEmpty())
			{
				Entry->SetStringField(TEXT("speaker"), SpeakerValue);
			}
		}

		// Copy the author tags object verbatim when present.
		const TSharedPtr<FJsonObject>* TagsObject = nullptr;
		if (LineObject->TryGetObjectField(TEXT("tags"), TagsObject) && TagsObject->IsValid())
		{
			Entry->SetObjectField(TEXT("tags"), *TagsObject);
		}

		LinesMap->SetObjectField(LineId, Entry);
		++OutLineCount;
	}

	SidecarRoot->SetObjectField(TEXT("lines"), LinesMap);

	FString SidecarJson;
	const TSharedRef<TJsonWriter<>> Writer =
		TJsonWriterFactory<>::Create(&SidecarJson);
	if (!FJsonSerializer::Serialize(SidecarRoot, Writer))
	{
		OutLineCount = 0;
		return FString();
	}

	return SidecarJson;
}

bool UInkpotDemoProsettaSyncSubsystem::UpdateStoryAssetFromCli(
	FMessageLog& MessageLog)
{
	// 1. Compiled story: the CLI wraps the bare ink JSON as { projectName, compiledAt, story }.
	FString CompiledWrapperJson;
	if (!FFileHelper::LoadFileToString(CompiledWrapperJson, *GetCliCompiledStoryPath()))
	{
		MessageLog.Error(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"MissingCliCompiledStory",
				"Prosetta-CLI compiled story not found at {0}. Run `prosetta-sync sync` first."),
			FText::FromString(GetCliCompiledStoryPath())));
		return false;
	}

	TSharedPtr<FJsonObject> CompiledRoot;
	const TSharedRef<TJsonReader<>> CompiledReader =
		TJsonReaderFactory<>::Create(CompiledWrapperJson);
	if (!FJsonSerializer::Deserialize(CompiledReader, CompiledRoot) || !CompiledRoot.IsValid())
	{
		MessageLog.Error(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"MalformedCliCompiledStory",
				"Prosetta-CLI compiled story at {0} is not valid JSON."),
			FText::FromString(GetCliCompiledStoryPath())));
		return false;
	}

	const TSharedPtr<FJsonObject>* StoryObject = nullptr;
	if (!CompiledRoot->TryGetObjectField(TEXT("story"), StoryObject) || !StoryObject->IsValid())
	{
		MessageLog.Error(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"MissingCliStoryField",
				"Prosetta-CLI compiled story at {0} has no 'story' field."),
			FText::FromString(GetCliCompiledStoryPath())));
		return false;
	}

	FString CompiledStoryJson;
	const TSharedRef<TJsonWriter<>> StoryWriter =
		TJsonWriterFactory<>::Create(&CompiledStoryJson);
	if (!FJsonSerializer::Serialize(StoryObject->ToSharedRef(), StoryWriter) ||
		CompiledStoryJson.TrimStartAndEnd().IsEmpty())
	{
		MessageLog.Error(FText::FromString(
			TEXT("Failed to extract the bare compiled story JSON from the Prosetta-CLI wrapper.")));
		return false;
	}

	bool bCreatedAsset = false;
	UInkpotStoryAsset* StoryAsset = LoadOrCreateStoryAsset(bCreatedAsset);
	if (!IsValid(StoryAsset))
	{
		MessageLog.Error(FText::FromString(
			TEXT("Failed to load or create /Game/InkpotDemo/Stories/ProsettaStory.")));
		return false;
	}

	const FScopedTransaction Transaction(
		NSLOCTEXT(
			"InkpotDemoProsettaSync",
			"UpdateCliStoryTransaction",
			"Update Prosetta-CLI story"));

	StoryAsset->Modify();
	StoryAsset->SetCompiledJSON(CompiledStoryJson);

	// 2. Line metadata: transform lines/lines.json into the plugin's keyed sidecar form.
	FString LinesJson;
	if (FFileHelper::LoadFileToString(LinesJson, *GetCliLinesPath()))
	{
		int32 LineCount = 0;
		const FString SidecarJson = BuildSidecarFromCliLines(LinesJson, LineCount);
		if (!SidecarJson.IsEmpty() && LineCount > 0)
		{
			StoryAsset->SetProsettaJSON(SidecarJson);
			MessageLog.Info(FText::Format(
				NSLOCTEXT(
					"InkpotDemoProsettaSync",
					"CliLineMetadataAttached",
					"Attached line metadata ({0} lines) from the Prosetta-CLI mirror."),
				FText::AsNumber(LineCount)));
		}
		else
		{
			MessageLog.Warning(FText::Format(
				NSLOCTEXT(
					"InkpotDemoProsettaSync",
					"CliLineMetadataUnusable",
					"Prosetta-CLI lines at {0} produced no usable metadata; segments will display stripped but unresolved."),
				FText::FromString(GetCliLinesPath())));
		}
	}
	else
	{
		MessageLog.Warning(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"CliLineMetadataMissing",
				"Prosetta-CLI lines not found at {0}; segments will display stripped but unresolved."),
			FText::FromString(GetCliLinesPath())));
	}

#if WITH_EDITORONLY_DATA
	StoryAsset->UpdateAssetInfo(GetCliCompiledStoryPath());
#endif

	bool bTagsGenerated = false;
	UInkpotImportPipelineLibrary::GenerateTAGs(StoryAsset, bTagsGenerated);
	if (!bTagsGenerated)
	{
		MessageLog.Warning(FText::FromString(
			TEXT("Gameplay tag regeneration did not complete cleanly for the Prosetta-CLI story asset.")));
	}

	StoryAsset->MarkPackageDirty();
	StoryAsset->PostEditChange();
	StoryAsset->GetOutermost()->MarkPackageDirty();

	BroadcastStoryAssetUpdated(StoryAsset);

	if (bCreatedAsset)
	{
		MessageLog.Info(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"CliCreatedStoryAsset",
				"Created the designated projected story asset at {0}."),
			FText::FromString(GetStoryAssetObjectPath())));
	}

	return true;
}

bool UInkpotDemoProsettaSyncSubsystem::ValidateEventHandlerPayload(
	FMessageLog& MessageLog)
{
	if (!FPaths::FileExists(GetEventHandlersPath()))
	{
		MessageLog.Warning(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"MissingEventHandlers",
				"No projected event-handlers payload was found at {0}."),
			FText::FromString(GetEventHandlersPath())));
		return true;
	}

	FString EventHandlersJson;
	if (!FFileHelper::LoadFileToString(EventHandlersJson, *GetEventHandlersPath()))
	{
		MessageLog.Error(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"UnreadableEventHandlers",
				"Failed to read the projected event-handlers payload at {0}."),
			FText::FromString(GetEventHandlersPath())));
		return false;
	}

	TSharedPtr<FJsonObject> RootObject;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(EventHandlersJson);
	if (!FJsonSerializer::Deserialize(Reader, RootObject) || !RootObject.IsValid())
	{
		MessageLog.Error(FText::Format(
			NSLOCTEXT(
				"InkpotDemoProsettaSync",
				"MalformedEventHandlers",
				"The projected event-handlers payload at {0} is not valid JSON."),
			FText::FromString(GetEventHandlersPath())));
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* HandlerValues = nullptr;
	if (!RootObject->TryGetArrayField(TEXT("handlers"), HandlerValues) || !HandlerValues)
	{
		MessageLog.Warning(FText::FromString(
			TEXT("The projected event-handlers payload does not contain a handlers array.")));
		return true;
	}

	if (!GEditor)
	{
		MessageLog.Warning(FText::FromString(
			TEXT("Editor world is unavailable; skipping Unreal actor and binding validation.")));
		return true;
	}

	UWorld* EditorWorld = GEditor->GetEditorWorldContext().World();
	if (!EditorWorld)
	{
		MessageLog.Warning(FText::FromString(
			TEXT("No editor world is loaded; skipping Unreal actor and binding validation.")));
		return true;
	}

	int32 UnrealBindingCount = 0;
	int32 ResolvedBindingCount = 0;
	int32 IssueCount = 0;

	for (const TSharedPtr<FJsonValue>& HandlerValue : *HandlerValues)
	{
		const TSharedPtr<FJsonObject> HandlerObject = HandlerValue.IsValid()
			? HandlerValue->AsObject()
			: nullptr;
		if (!HandlerObject.IsValid())
		{
			continue;
		}

		const FString HandlerId =
			InkpotDemoProsetta::GetJsonStringField(HandlerObject, TEXT("id"));
		const TArray<TSharedPtr<FJsonValue>>* BindingValues = nullptr;
		if (!HandlerObject->TryGetArrayField(TEXT("bindings"), BindingValues) ||
			!BindingValues)
		{
			continue;
		}

		for (const TSharedPtr<FJsonValue>& BindingValue : *BindingValues)
		{
			const TSharedPtr<FJsonObject> BindingObject = BindingValue.IsValid()
				? BindingValue->AsObject()
				: nullptr;
			if (!BindingObject.IsValid())
			{
				continue;
			}

			const FString EngineName =
				InkpotDemoProsetta::GetJsonStringField(BindingObject, TEXT("engine"));
			if (!EngineName.IsEmpty() && !EngineName.Equals(TEXT("unreal"), ESearchCase::IgnoreCase))
			{
				continue;
			}

			UnrealBindingCount += 1;

			const FString BindingId =
				InkpotDemoProsetta::GetJsonStringField(BindingObject, TEXT("id"));
			const FString ActorPath =
				InkpotDemoProsetta::GetJsonStringField(BindingObject, TEXT("unrealActorPath"));
			const FString ActorGuid =
				InkpotDemoProsetta::GetJsonStringField(BindingObject, TEXT("unrealActorGuid"));
			const FString ComponentName =
				InkpotDemoProsetta::GetJsonStringField(BindingObject, TEXT("unrealComponentName"));
			const FString DelegateName =
				InkpotDemoProsetta::GetJsonStringField(BindingObject, TEXT("unrealBoundDelegate"));
			const FString FunctionName =
				InkpotDemoProsetta::GetJsonStringField(BindingObject, TEXT("unrealUFunctionName"));

			AActor* ActorByPath =
				InkpotDemoProsetta::ResolveActorByPath(EditorWorld, ActorPath);
			AActor* ActorByGuid =
				InkpotDemoProsetta::ResolveActorByGuid(EditorWorld, ActorGuid);
			AActor* ResolvedActor = ActorByPath ? ActorByPath : ActorByGuid;

			if (ActorByPath && ActorByGuid && ActorByPath != ActorByGuid)
			{
				IssueCount += 1;
				MessageLog.Warning(FText::FromString(FString::Printf(
					TEXT("Handler %s binding %s resolves %s by path but %s by guid."),
					*HandlerId,
					*BindingId,
					*ActorByPath->GetPathName(),
					*ActorByGuid->GetPathName())));
				continue;
			}

			if (!IsValid(ResolvedActor))
			{
				IssueCount += 1;
				MessageLog.Warning(FText::FromString(FString::Printf(
					TEXT("Handler %s binding %s could not resolve an Unreal actor from path '%s' or guid '%s'."),
					*HandlerId,
					*BindingId,
					*ActorPath,
					*ActorGuid)));
				continue;
			}

			UObject* TargetObject = ResolvedActor;
			if (!ComponentName.IsEmpty())
			{
				UActorComponent* Component =
					InkpotDemoProsetta::ResolveComponent(ResolvedActor, ComponentName);
				if (!IsValid(Component))
				{
					IssueCount += 1;
					MessageLog.Warning(FText::FromString(FString::Printf(
						TEXT("Handler %s binding %s resolved actor %s, but component '%s' was not found."),
						*HandlerId,
						*BindingId,
						*ResolvedActor->GetPathName(),
						*ComponentName)));
					continue;
				}

				TargetObject = Component;
			}

			if (!DelegateName.IsEmpty() &&
				!InkpotDemoProsetta::HasDelegateProperty(TargetObject, DelegateName))
			{
				IssueCount += 1;
				MessageLog.Warning(FText::FromString(FString::Printf(
					TEXT("Handler %s binding %s could not find delegate '%s' on %s."),
					*HandlerId,
					*BindingId,
					*DelegateName,
					*TargetObject->GetPathName())));
				continue;
			}

			if (!FunctionName.IsEmpty() &&
				!TargetObject->FindFunction(FName(*FunctionName)))
			{
				IssueCount += 1;
				MessageLog.Warning(FText::FromString(FString::Printf(
					TEXT("Handler %s binding %s could not find UFunction '%s' on %s."),
					*HandlerId,
					*BindingId,
					*FunctionName,
					*TargetObject->GetPathName())));
				continue;
			}

			ResolvedBindingCount += 1;
		}
	}

	MessageLog.Info(FText::FromString(FString::Printf(
		TEXT("Validated %d Unreal event binding(s); %d resolved cleanly and %d reported issue(s)."),
		UnrealBindingCount,
		ResolvedBindingCount,
		IssueCount)));

	return true;
}
