#include "InkpotDemoEditor.h"

#include "Editor.h"
#include "InkpotDemoProsettaSyncSubsystem.h"
#include "ToolMenus.h"

#define LOCTEXT_NAMESPACE "InkpotDemoEditor"

void FInkpotDemoEditorModule::StartupModule()
{
	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(
			this,
			&FInkpotDemoEditorModule::RegisterMenus));
}

void FInkpotDemoEditorModule::ShutdownModule()
{
	UToolMenus::UnregisterOwner(this);
}

void FInkpotDemoEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* ToolsMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
	FToolMenuSection& Section = ToolsMenu->FindOrAddSection("InkpotDemo");

	// Default ingestion path: the Prosetta-CLI mirror.
	Section.AddMenuEntry(
		"InkpotDemo.SyncProsettaCli",
		LOCTEXT("SyncProsettaCliLabel", "Sync Prosetta (CLI)"),
		LOCTEXT(
			"SyncProsettaCliTooltip",
			"Refresh /Game/InkpotDemo/Stories/ProsettaStory from the Prosetta-CLI mirror "
			"(Saved/Prosetta/compiled/story.json + lines/lines.json)."),
		FSlateIcon(),
		FToolMenuExecuteAction::CreateRaw(
			this,
			&FInkpotDemoEditorModule::HandleSyncProsettaCli));

	// Legacy Desktop projection path ( retained, deferred for future work ).
	Section.AddMenuEntry(
		"InkpotDemo.SyncProsettaProjection",
		LOCTEXT("SyncProsettaProjectionLabel", "Sync Prosetta Projection"),
		LOCTEXT(
			"SyncProsettaProjectionTooltip",
			"Refresh /Game/InkpotDemo/Stories/ProsettaStory from Saved/Prosetta without recompiling Ink."),
		FSlateIcon(),
		FToolMenuExecuteAction::CreateRaw(
			this,
			&FInkpotDemoEditorModule::HandleSyncProsettaProjection));
}

void FInkpotDemoEditorModule::HandleSyncProsettaCli(
	const FToolMenuContext& MenuContext)
{
	if (!GEditor)
	{
		return;
	}

	if (UInkpotDemoProsettaSyncSubsystem* SyncSubsystem =
			GEditor->GetEditorSubsystem<UInkpotDemoProsettaSyncSubsystem>())
	{
		SyncSubsystem->SyncFromCli();
	}
}

void FInkpotDemoEditorModule::HandleSyncProsettaProjection(
	const FToolMenuContext& MenuContext)
{
	if (!GEditor)
	{
		return;
	}

	if (UInkpotDemoProsettaSyncSubsystem* SyncSubsystem =
			GEditor->GetEditorSubsystem<UInkpotDemoProsettaSyncSubsystem>())
	{
		SyncSubsystem->SyncProjectedInkData();
	}
}

IMPLEMENT_MODULE(FInkpotDemoEditorModule, InkpotDemoEditor)

#undef LOCTEXT_NAMESPACE
