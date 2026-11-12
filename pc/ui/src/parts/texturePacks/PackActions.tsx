import type { TTexturePacksLayout } from "@/types/texturePacks";
import { ButtonRow } from "@/components/buttons/ButtonRow";

export interface IPackActionsProps {
  layout: TTexturePacksLayout;
  allEnabled: boolean;
  moving: boolean;
  canMove: boolean;
  focus: number | null;
  onFocus: (button: number) => void;
  onPress: (button: number) => void;
}

export function PackActions({ layout, allEnabled, moving, canMove, focus, onFocus, onPress }: IPackActionsProps) {
  const buttons = [
    { label: moving ? "Place Here" : "Change Load Order", disabled: !canMove },
    { label: allEnabled ? "Turn All Off" : "Turn All On" },
    { label: "Reload Packs" },
  ];
  const buttonWidth = Math.floor((layout.actions.width - layout.buttonGap * (buttons.length - 1)) / buttons.length);

  return (
    <ButtonRow
      box={layout.actions}
      buttons={buttons}
      buttonWidth={buttonWidth}
      height={layout.buttonHeight}
      gap={layout.buttonGap}
      font={layout.buttonFont}
      focus={focus}
      onFocus={onFocus}
      onPress={onPress}
    />
  );
}
