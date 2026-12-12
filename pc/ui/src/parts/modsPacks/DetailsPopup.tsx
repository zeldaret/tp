import { useState } from "react";
import type { ReactNode } from "react";
import type { TRowButton } from "@/types/buttons";
import { EKeyLayer, EMenuKey } from "@/types/input";
import type { TDetailsPopupLayout } from "@/types/modsPacks";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { PanelFrame } from "@/components/panels/PanelFrame";
import "./detailsPopup.css";

const closeButton: TRowButton = { label: "Close" };

export interface IDetailsPopupProps {
  layout: TDetailsPopupLayout;
  buttons: readonly TRowButton[];
  onPress: (index: number) => void;
  onClose: () => void;
  children: ReactNode;
}

export function DetailsPopup({ layout, buttons, onPress, onClose, children }: IDetailsPopupProps) {
  const { screen } = useUiScale();
  const sound = useUiSound();
  const [focus, setFocus] = useState(0);
  const allButtons = [...buttons, closeButton];
  const closeIndex = buttons.length;
  const { card, actions, buttonGap } = layout;
  const buttonWidth = Math.floor((actions.width - buttonGap * (allButtons.length - 1)) / allButtons.length);

  const close = (): void => {
    sound.click();
    onClose();
  };

  const press = (index: number): void => {
    if (allButtons[index]?.disabled) return;

    if (index === closeIndex) close();
    else onPress(index);
  };

  const focusOn = (index: number): void => {
    if (index === focus || index < 0 || index > closeIndex) return;

    sound.hover();
    setFocus(index);
  };

  useMenuKeys(
    true,
    (key) => {
      if (key === EMenuKey.Back) close();
      else if (key === EMenuKey.Left) focusOn(focus - 1);
      else if (key === EMenuKey.Right) focusOn(focus + 1);
      else if (key === EMenuKey.Confirm) press(Math.min(focus, closeIndex));
    },
    EKeyLayer.Dialog,
  );

  return (
    <box className="detailsPopupShade" style={{ width: screen.width, height: screen.height }} onClick={close}>
      <box
        className="detailsPopupCard"
        style={{ left: card.left, top: card.top, width: card.width, height: card.height }}
        onClick={(event) => event.stopPropagation()}
      >
        <PanelFrame width={card.width} height={card.height} />
        {children}
        <ButtonRow
          box={actions}
          buttons={allButtons}
          buttonWidth={buttonWidth}
          height={actions.height}
          gap={buttonGap}
          font={layout.buttonFont}
          focus={Math.min(focus, closeIndex)}
          onFocus={focusOn}
          onPress={press}
        />
      </box>
    </box>
  );
}
