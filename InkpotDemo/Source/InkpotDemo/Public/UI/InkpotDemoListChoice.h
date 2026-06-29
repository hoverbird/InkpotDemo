#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/IUserObjectListEntry.h"
#include "InkpotDemoListChoice.generated.h"

class UProsettaLine;

UCLASS(BlueprintType, Blueprintable)
class INKPOTDEMO_API UInkpotDemoListChoice : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintImplementableEvent, Category="InkpotDemo", meta=(DisplayName="OnTextUpdate"))
	void ReceiveOnTextUpdate( const FText& InText );

	// Fired alongside OnTextUpdate with the hydrated <prosetta> segments for this choice
	// ( empty when the choice carries no Prosetta markup ).
	UFUNCTION(BlueprintImplementableEvent, Category="InkpotDemo", meta=(DisplayName="OnProsettaSegments"))
	void ReceiveOnProsettaSegments( const TArray<UProsettaLine*>& InSegments );

	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
};
