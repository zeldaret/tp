import { ENameKeyAction } from "@/types/nameEntry";
import type { TNameCursor, TNameEntryLayout, TNameKey } from "@/types/nameEntry";
import { keyLabel } from "@/utils/nameEntry/keyLabel";
import { keyOffset } from "@/utils/nameEntry/keyOffset";
import { nameKeys } from "./nameKeys";
import "./nameKeyboard.css";

export interface INameKeyboardProps {
  layout: TNameEntryLayout;
  cursor: TNameCursor;
  upper: boolean;
  doneLabel: string;
  onHover: (cursor: TNameCursor) => void;
  onPress: (key: TNameKey) => void;
}

export function NameKeyboard({ layout, cursor, upper, doneLabel, onHover, onPress }: INameKeyboardProps) {
  const { keyboard, keyHeight, keyGap, keyUnit, keyRadius, keyFont } = layout;

  return (
    <box className="nameKeyboard" style={keyboard}>
      {nameKeys.map((row, rowIndex) =>
        row.map((key, column) => {
          const selected = cursor.row === rowIndex && cursor.column === column;
          const lit = key.action === ENameKeyAction.Shift && upper;
          const className = selected ? "nameKey nameKeySelected" : lit ? "nameKey nameKeyLit" : "nameKey";

          return (
            <box
              key={`${rowIndex}-${column}`}
              className={className}
              style={{
                left: Math.round(keyOffset(row, column) * keyUnit),
                top: rowIndex * (keyHeight + keyGap),
                width: Math.round(key.span * keyUnit - keyGap),
                height: keyHeight,
                borderRadius: keyRadius,
              }}
              onPointerEnter={() => onHover({ row: rowIndex, column })}
              onClick={() => onPress(key)}
            >
              <text className={selected ? "nameKeyLabel nameKeyLabelOn" : "nameKeyLabel"} style={{ fontSize: keyFont }}>
                {keyLabel(key, upper, doneLabel)}
              </text>
            </box>
          );
        }),
      )}
    </box>
  );
}
