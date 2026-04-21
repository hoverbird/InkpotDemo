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
	if (UToolMenus::IsToolMenusAvailable())
	{
		UToolMenus::UnregisterOwner(this);
	}
}

void FInkpotDemoEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* ToolsMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
	FToolMenuSection& Section = ToolsMenu->FindOrAddSection("InkpotDemo");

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
