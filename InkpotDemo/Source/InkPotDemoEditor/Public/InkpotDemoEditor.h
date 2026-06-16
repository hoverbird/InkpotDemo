#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

struct FToolMenuContext;

class FInkpotDemoEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();
	void HandleSyncProsettaProjection(const FToolMenuContext& MenuContext);
	void HandleSyncProsettaCli(const FToolMenuContext& MenuContext);
};
