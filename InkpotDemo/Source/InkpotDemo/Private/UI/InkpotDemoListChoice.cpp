#include "UI/InkpotDemoListChoice.h"
#include "Inkpot/InkpotChoice.h"
#include "Inkpot/Prosetta/ProsettaLine.h"

void UInkpotDemoListChoice::NativeOnListItemObjectSet(UObject* InListItemObject)
{
	UInkpotChoice *choice = Cast<UInkpotChoice>(InListItemObject);
	if(!choice)
		return;

	// GetString() now returns clean text with any <prosetta> markup stripped.
	FText text = FText::FromString( choice->GetString() );
	ReceiveOnTextUpdate( text );

	// UInkpotChoice derives from UInkpotLine, so choice text is parsed for Prosetta
	// segments too; surface them for speaker / mood-driven choice styling.
	ReceiveOnProsettaSegments( choice->GetProsettaSegments() );
}
