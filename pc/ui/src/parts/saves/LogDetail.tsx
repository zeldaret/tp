import { useState } from "react";
import type { TRowButton } from "@/types/buttons";
import { EMenuKey } from "@/types/input";
import { ELogAction } from "@/types/saves";
import type { TSaveSlot, TSavesLayout } from "@/types/saves";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { ButtonRow } from "@/components/buttons/ButtonRow";
import { Panel } from "@/components/panels/Panel";
import { formatPlayTime } from "@/utils/format/formatPlayTime";
import { formatSavedAt } from "@/utils/format/formatSavedAt";
import { panelBody } from "@/utils/panels/panelBody";
import { SaveSlotCard } from "./SaveSlotCard";
import "./logDetail.css";

const logActions: readonly TRowButton[] = [
  { label: "Copy", disabled: true },
  { label: "Start" },
  { label: "Erase", danger: true, disabled: true },
];

export interface ILogDetailProps {
  layout: TSavesLayout;
  filename: string;
  slot: TSaveSlot;
  onStart: () => void;
  onBack: () => void;
}

export function LogDetail({ layout, filename, slot, onStart, onBack }: ILogDetailProps) {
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
  const body = panelBody(ui, logDetail, true);

  const columns: [string, string][][] = [
    [
      ["HERO", slot.name ?? ""],
      ["HORSE", slot.horseName ?? ""],
      ["LOCATION", slot.location ?? ""],
      ["LAST PLAYED", formatSavedAt(slot.lastPlayedISO)],
    ],
    [
      ["HEART CONTAINERS", String(slot.hearts)],
      ["RUPEES", String(slot.rupees)],
      ["TOTAL PLAY TIME", formatPlayTime(slot.hours)],
      ["SAVE FILE", `${filename}  ·  LOG ${slot.index + 1}`],
    ],
  ];

  const columnWidth = Math.round((body.width - px(40)) / 2);
  const keyWidth = Math.round(columnWidth * 0.44);
  const actionGap = px(28);
  const actionWidth = Math.min(layout.buttonWidth, Math.round((actionsBox.width - actionGap * 2) / 3));

  return (
    <>
      <box className="logDetailCard" style={{ left: logCard.left, top: logCard.top }}>
        <SaveSlotCard width={logCard.width} height={logCard.height} slot={slot} selected={false} />
      </box>
      <Panel box={logDetail} title="Record">
        <box className="logDetailStats" style={{ width: body.width, height: body.height }}>
          {columns.map((column, c) => (
            <box key={c} className="logDetailColumn" style={{ width: columnWidth, marginLeft: c === 0 ? px(10) : px(20) }}>
              {column.map(([key, value]) => (
                <box key={key} className="logDetailStat" style={{ marginBottom: px(14) }}>
                  <text className="logDetailKey" style={{ fontSize: layout.smallFont, width: keyWidth }}>
                    {key}
                  </text>
                  <text className="logDetailValue" style={{ fontSize: layout.bodyFont }}>
                    {value}
                  </text>
                </box>
              ))}
            </box>
          ))}
        </box>
      </Panel>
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
