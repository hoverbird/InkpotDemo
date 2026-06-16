#include "UI/InkpotDemoWidget.h"
#include "Inkpot/InkpotLine.h"
#include "Inkpot/Prosetta/ProsettaLine.h"


void UInkpotDemoWidget::ShowStory( UInkpotStory *InStory )
{
	InkStory = InStory;
	ReceiveOnShowStory( InkStory );
}


void UInkpotDemoWidget::ProcessLine( UInkpotLine *InLine, FText &OutCleanText, TArray<UProsettaLine*> &OutSegments )
{
	OutCleanText = FText::GetEmpty();
	OutSegments.Reset();

	if( !InLine )
		return;

	OutCleanText = FText::FromString( InLine->GetString() );
	OutSegments = InLine->GetProsettaSegments();
}


