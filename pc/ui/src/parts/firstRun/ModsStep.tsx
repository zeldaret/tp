import { useState } from "react";
import type { EModsChoice, TFirstRunLayout } from "@/types/firstRun";
import { EMenuKey } from "@/types/input";
import { useMenuKeys, useUiSound } from "@/hooks";
import { useCardFocus } from "@/hooks/firstRun/useCardFocus";
import { confirmBackLegend } from "@/components/buttons/prompts";
import { FrameButton } from "@/components/buttons/FrameButton";
import { PageFrame } from "@/components/page/PageFrame";
import { ChoiceStep } from "./ChoiceStep";
import { modsCards } from "./modsCards";

const firstCardFocus = 0;
const lastCardFocus = modsCards.length - 1;
const confirmFocus = modsCards.length;

export interface IModsStepProps {
  layout: TFirstRunLayout;
  onBack: () => void;
  onDone: (choice: EModsChoice) => void;
}

export function ModsStep({ layout, onBack, onDone }: IModsStepProps) {
  const sound = useUiSound();
  const { focus, lastCard, focusOn, setFocus } = useCardFocus(modsCards.length);
  const [choice, setChoice] = useState<EModsChoice | null>(null);
  const onCard = focus <= lastCardFocus;

  const choose = (index: number): void => {
    const card = modsCards[index];
    if (!card) return;

    sound.click();
    setChoice(card.value);
    setFocus(confirmFocus);
  };

  const confirm = (): void => {
    if (!choice) return;

    sound.click();
    onDone(choice);
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Left && onCard && focus > firstCardFocus) focusOn(focus - 1);
    else if (key === EMenuKey.Right && onCard && focus < lastCardFocus) focusOn(focus + 1);
    else if (key === EMenuKey.Down && onCard && choice) focusOn(confirmFocus);
    else if (key === EMenuKey.Up && focus === confirmFocus) focusOn(lastCard);
    else if (key === EMenuKey.Back) {
      sound.click();
      onBack();
    } else if (key === EMenuKey.Confirm) {
      if (onCard) choose(focus);
      else confirm();
    }
  });

  return (
    <PageFrame title="Install Official Mods?" legend={confirmBackLegend}>
      <ChoiceStep
        layout={layout}
        subtitle="Adds features like a Boss Rush mode and achievements."
        cards={modsCards}
        focus={focus}
        chosen={choice}
        onFocusCard={focusOn}
        onChooseCard={choose}
      >
        <box className="choiceStepRow" style={{ marginTop: layout.rowGap }}>
          <FrameButton
            width={layout.buttonWidth}
            height={layout.buttonHeight}
            font={layout.buttonFont}
            label="Confirm"
            selected={focus === confirmFocus}
            disabled={choice === null}
            onHover={() => focusOn(confirmFocus)}
            onPress={confirm}
          />
        </box>
      </ChoiceStep>
    </PageFrame>
  );
}
