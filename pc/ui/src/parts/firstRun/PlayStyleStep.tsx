import { useState } from "react";
import type { EPlayStyle, TFirstRunLayout } from "@/types/firstRun";
import { EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { useMenuKeys, useUiSound } from "@/hooks";
import { useCardFocus } from "@/hooks/firstRun/useCardFocus";
import { FrameButton } from "@/components/buttons/FrameButton";
import { PageFrame } from "@/components/page/PageFrame";
import { CheckRow } from "./CheckRow";
import { ChoiceStep } from "./ChoiceStep";
import { playStyleCards } from "./playStyleCards";

const legend: readonly TLegendEntry[] = [{ key: EMenuKey.Confirm, label: "Select" }];
const firstCardFocus = 0;
const lastCardFocus = playStyleCards.length - 1;
const toggleFocus = playStyleCards.length;
const confirmFocus = playStyleCards.length + 1;

export interface IPlayStyleStepProps {
  layout: TFirstRunLayout;
  onDone: (style: EPlayStyle, menuEnabled: boolean) => void;
}

export function PlayStyleStep({ layout, onDone }: IPlayStyleStepProps) {
  const sound = useUiSound();
  const { focus, lastCard, focusOn, setFocus } = useCardFocus(playStyleCards.length);
  const [style, setStyle] = useState<EPlayStyle | null>(null);
  const [menuEnabled, setMenuEnabled] = useState(true);
  const onCard = focus <= lastCardFocus;

  const choose = (index: number): void => {
    const card = playStyleCards[index];
    if (!card) return;

    sound.click();
    setStyle(card.value);
    setFocus(confirmFocus);
  };

  const toggleMenu = (): void => {
    sound.click();
    setFocus(toggleFocus);
    setMenuEnabled(!menuEnabled);
  };

  const confirm = (): void => {
    if (!style) return;

    sound.click();
    onDone(style, menuEnabled);
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Left && onCard && focus > firstCardFocus) focusOn(focus - 1);
    else if (key === EMenuKey.Right && onCard && focus < lastCardFocus) focusOn(focus + 1);
    else if (key === EMenuKey.Down) focusOn(onCard ? toggleFocus : style ? confirmFocus : focus);
    else if (key === EMenuKey.Up) focusOn(focus === confirmFocus ? toggleFocus : lastCard);
    else if (key === EMenuKey.Confirm) {
      if (onCard) choose(focus);
      else if (focus === toggleFocus) toggleMenu();
      else confirm();
    }
  });

  return (
    <PageFrame title="Choose Your Path" legend={legend}>
      <ChoiceStep
        layout={layout}
        subtitle="How would you like to experience Twilight Princess?"
        cards={playStyleCards}
        focus={focus}
        chosen={style}
        onFocusCard={focusOn}
        onChooseCard={choose}
      >
        <box className="choiceStepRow" style={{ marginTop: layout.rowGap }}>
          <CheckRow
            width={layout.checkWidth}
            height={layout.checkHeight}
            font={layout.checkFont}
            label="Enable Courage Reborn menu"
            checked={menuEnabled}
            focused={focus === toggleFocus}
            onHover={() => focusOn(toggleFocus)}
            onToggle={toggleMenu}
          />
        </box>
        <box className="choiceStepRow" style={{ marginTop: layout.buttonGap }}>
          <FrameButton
            width={layout.buttonWidth}
            height={layout.buttonHeight}
            font={layout.buttonFont}
            label="Confirm"
            selected={focus === confirmFocus}
            disabled={style === null}
            onHover={() => focusOn(confirmFocus)}
            onPress={confirm}
          />
        </box>
      </ChoiceStep>
    </PageFrame>
  );
}
