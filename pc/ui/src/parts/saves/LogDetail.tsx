import { useState } from "react";
import type { TRowButton } from "@/types/buttons";
import { EMenuKey } from "@/types/input";
import { ELogAction } from "@/types/saves";
import type { TSaveSlot, TSavesLayout } from "@/types/saves";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { QuestLogPanel } from "./record/QuestLogPanel";
import { SaveSlotCard } from "./SaveSlotCard";
import "./logDetail.css";

const logActions: readonly TRowButton[] = [
  { label: "Copy", disabled: true },
  { label: "Start" },
  { label: "Erase", danger: true, disabled: true },
];

export interface ILogDetailProps {
  layout: TSavesLayout;
  slot: TSaveSlot;
  onStart: () => void;
  onBack: () => void;
}

export function LogDetail({ layout, slot, onStart, onBack }: ILogDetailProps) {
  const ui = useUiScale();
  const { px } = ui;
  const sound = useUiSound();
  const [focus, setFocus] = useState(ELogAction.Start);

  const focusOn = (next: ELogAction): void => {
    if (next === focus || logActions[next]?.disabled) return;

    sound.hover();
    setFocus(next);
  };

  const move = (delta: number): void => {
    let next = focus + delta;
    while (logActions[next]?.disabled) next += delta;
    if (logActions[next]) focusOn(next);
  };

  const press = (action: ELogAction): void => {
    if (action === ELogAction.Start) onStart();
  };

  useMenuKeys(true, (key) => {
    if (key === EMenuKey.Back) onBack();
    else if (key === EMenuKey.Left) move(-1);
    else if (key === EMenuKey.Right) move(1);
    else if (key === EMenuKey.Confirm) press(focus);
  });

  const { logCard, logDetail, logActions: actionsBox } = layout;

  const actionGap = px(28);
  const actionWidth = Math.min(layout.buttonWidth, Math.round((actionsBox.width - actionGap * 2) / 3));

  return (
    <>
      <box className="logDetailCard" style={{ left: logCard.left, top: logCard.top }}>
        <SaveSlotCard width={logCard.width} height={logCard.height} slot={slot} selected={false} />
      </box>
      <QuestLogPanel box={logDetail} slot={slot} />
      <ButtonRow
        box={actionsBox}
        buttons={logActions}
        buttonWidth={actionWidth}
        height={actionsBox.height}
        gap={actionGap}
        font={layout.buttonFont}
        focus={focus}
        onFocus={focusOn}
        onPress={press}
      />
    </>
  );
}
