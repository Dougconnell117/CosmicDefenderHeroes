#pragma once
#include "Input/DragAndDrop.h"
#include "HeroEquipment.h"
#include "Widgets/Text/STextBlock.h"

class FGearDrag final : public FDragDropOperation
{
public:
    DRAG_DROP_OPERATOR_TYPE(FGearDrag, FDragDropOperation)
    void Initialize() { Construct(); }
    int32 Index = INDEX_NONE;
    int32 Revision = 0;
    FString Label;
    virtual TSharedPtr<SWidget> GetDefaultDecorator() const override
    {
        return SNew(STextBlock).Text(FText::FromString(Label));
    }
};
