import { useState } from "react";
import { EKeyLayer, EMenuKey } from "@/types/input";
import { ENameKeyAction } from "@/types/nameEntry";
import type { TNameCursor, TNameKey } from "@/types/nameEntry";
import { useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { Panel } from "@/components/panels/Panel";
import { NameKeyboard } from "@/parts/nameEntry/NameKeyboard";
import { wrapIndex } from "@/utils/math/wrapIndex";
import { keyAt } from "@/utils/nameEntry/keyAt";
import { keyOffset } from "@/utils/nameEntry/keyOffset";
import { reportKeyboardLayout } from "./reportKeyboardLayout";
import { reportKeys } from "./reportKeys";
import "./reportKeyboard.css";

const firstLetter: TNameCursor = { row: 1, column: 0 };

export interface IReportKeyboardProps {
  title: string;
  value: string;
  limit: number;
  capital: boolean;
  onChange: (value: string) => void;
  onDone: () => void;
}

export function ReportKeyboard({ title, value, limit, capital, onChange, onDone }: IReportKeyboardProps) {
  const ui = useUiScale();
  const { screen, px } = ui;
  const sound = useUiSound();
  const layout = reportKeyboardLayout(ui);
  const [upper, setUpper] = useState(capital && value.length === 0);
  const [cursor, setCursor] = useState(firstLetter);

  const type = (character: string): void => {
    onChange((value + character).slice(0, limit));
    if (character !== " ") setUpper(false);
  };

  const erase = (): void => onChange([...value].slice(0, -1).join(""));

  const press = (key: TNameKey): void => {
    sound.click();
    if (key.action === ENameKeyAction.Type) type(upper ? key.label.toUpperCase() : key.label);
    else if (key.action === ENameKeyAction.Space) type(" ");
    else if (key.action === ENameKeyAction.Shift) setUpper(!upper);
    else if (key.action === ENameKeyAction.Delete) erase();
    else onDone();
  };

  const hover = (next: TNameCursor): void => {
    if (next.row === cursor.row && next.column === cursor.column) return;

    sound.hover();
    setCursor(next);
  };

  const moveRow = (delta: number): void => {
    const current = reportKeys[cursor.row] ?? [];
    const center = keyOffset(current, cursor.column) + (current[cursor.column]?.span ?? 0) / 2;
    const row = wrapIndex(cursor.row + delta, reportKeys.length);
    hover({ row, column: keyAt(reportKeys[row] ?? [], center) });
  };

  const moveColumn = (delta: number): void => {
    const count = reportKeys[cursor.row]?.length ?? 0;
    hover({ row: cursor.row, column: wrapIndex(cursor.column + delta, count) });
  };

  useMenuKeys(
    true,
    (key) => {
      if (key === EMenuKey.Up) moveRow(-1);
      else if (key === EMenuKey.Down) moveRow(1);
      else if (key === EMenuKey.Left) moveColumn(-1);
      else if (key === EMenuKey.Right) moveColumn(1);
      else if (key === EMenuKey.Back) {
        sound.click();
        onDone();
      } else if (key === EMenuKey.Extra) erase();
      else if (key === EMenuKey.Prev) setUpper(!upper);
      else if (key === EMenuKey.Next) type(" ");
      else {
        const pressed = reportKeys[cursor.row]?.[cursor.column];
        if (pressed) press(pressed);
      }
    },
    EKeyLayer.Dialog,
  );

  const lineHeight = Math.round(layout.textFont * 1.4);
  const padding = px(16);

  return (
    <box className="reportKeyboard" style={{ width: screen.width, height: screen.height }} onClick={(event) => event.stopPropagation()}>
      <Panel box={layout.panel} title={title}>
        <box className="reportKeyboardText" style={{ ...layout.text, borderRadius: px(6) }}>
          <text className="reportKeyboardValue" style={{ left: padding, bottom: padding, fontSize: layout.textFont, width: layout.text.width - padding * 2, lineHeight: `${lineHeight}px` }}>
            {`${value}|`}
          </text>
        </box>
        <NameKeyboard layout={layout} rows={reportKeys} cursor={cursor} upper={upper} doneLabel="Done" onHover={hover} onPress={press} />
      </Panel>
    </box>
  );
}
