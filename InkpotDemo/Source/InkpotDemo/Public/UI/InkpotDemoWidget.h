#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InkpotDemoWidget.generated.h"

class UInkpotStory;
class UInkpotLine;
class UProsettaLine;

UCLASS(Abstract, Blueprintable)
class INKPOTDEMO_API UInkpotDemoWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="InkpotDemo")
	void ShowStory( UInkpotStory *Story );

	UFUNCTION(BlueprintImplementableEvent, Category="InkpotDemo", meta=(DisplayName="OnShowStory"))
	void ReceiveOnShowStory( UInkpotStory *Story );

	// Convenience splitter for the line-display path: returns the clean ( markup-stripped )
	// text plus the hydrated <prosetta> segments ( empty when the line has no markup ).
	UFUNCTION(BlueprintCallable, Category="InkpotDemo")
	void ProcessLine( UInkpotLine *Line, FText &OutCleanText, TArray<UProsettaLine*> &OutSegments );

private:
	UPROPERTY(VisibleAnywhere, Transient )
	TObjectPtr<UInkpotStory> InkStory{nullptr};
};
