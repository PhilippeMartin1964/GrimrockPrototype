#include "UI/GridItemExaminationStatWidget.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "GridStatIconLookup.h"

bool UGridItemExaminationStatWidget::PresentFact(const FGridWeaponTooltipFact& Fact)
{
	if (Fact.StatId.IsNone() || !Image_StatIcon || !Text_Label || !Text_Value)
	{
		return false;
	}
	Text_Label->SetText(Fact.Label);
	Text_Value->SetText(Fact.ValueText);
	UTexture2D* Icon = GridStatIconLookup::Find(StatIconTextures, Fact.StatId);
	Image_StatIcon->SetBrushFromTexture(Icon, false);
	// Preserve the Designer's alignment even when no icon is authored.
	Image_StatIcon->SetVisibility(Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	return true;
}
