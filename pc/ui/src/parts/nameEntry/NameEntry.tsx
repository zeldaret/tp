import { useEffect, useState } from "react";
import { EKeyLayer, EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { ENameField, ENameKeyAction } from "@/types/nameEntry";
import type { TNameCursor, TNameKey, TNewGameNames } from "@/types/nameEntry";
import { pressMenuKey, useMenuKeys, useUiScale, useUiSound } from "@/hooks";
import { FrameButton } from "@/components/buttons/FrameButton";
import { PromptGlyph } from "@/components/buttons/PromptGlyph";
import { Panel } from "@/components/panels/Panel";
import { wrapIndex } from "@/utils/math/wrapIndex";
import { appendName } from "@/utils/nameEntry/appendName";
import { finalName } from "@/utils/nameEntry/finalName";
import { keyAt } from "@/utils/nameEntry/keyAt";
import { keyOffset } from "@/utils/nameEntry/keyOffset";
import { NameField } from "./NameField";
import { NameKeyboard } from "./NameKeyboard";
import { nameEntryLayout } from "./nameEntryLayout";
import { nameKeys } from "./nameKeys";
import { defaultNames, nameCharacters } from "./nameRules";
import "./nameEntry.css";

const legend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Select" },
  { key: EMenuKey.Back, label: "Delete" },
  { key: EMenuKey.Extra, label: "Shift" },
];

const nameFields: readonly ENameField[] = [ENameField.Hero, ENameField.Horse];

const fieldLabels: Readonly<Record<ENameField, string>> = {
  [ENameField.Hero]: "HERO",
  [ENameField.Horse]: "HORSE",
};

const fieldDefaults: Readonly<Record<ENameField, string>> = {
  [ENameField.Hero]: defaultNames.playerName,
  [ENameField.Horse]: defaultNames.horseName,
};

export interface INameEntryProps {
  onConfirm: (names: TNewGameNames) => void;
  onCancel: () => void;
}

export function NameEntry({ onConfirm, onCancel }: INameEntryProps) {
  const ui = useUiScale();
  const { screen, px } = ui;
  const sound = useUiSound();
  const layout = nameEntryLayout(ui);
  const [names, setNames] = useState<Record<ENameField, string>>(fieldDefaults);
  const [field, setField] = useState(ENameField.Hero);
  const [editing, setEditing] = useState(false);
  const [upper, setUpper] = useState(false);
  const [cursor, setCursor] = useState<TNameCursor>({ row: 0, column: 0 });

  const name = names[field];

  const updateName = (change: (value: string) => string): void => setNames((current) => ({ ...current, [field]: change(current[field]) }));

  const type = (text: string): void => {
    if (name.length === 0) setUpper(false);
    updateName((value) => appendName(value, text));
  };

  const erase = (): void => {
    if (name.length <= 1) setUpper(true);
    updateName((value) => value.slice(0, -1));
  };

  const selectField = (next: ENameField): void => {
    if (next === field) return;

    sound.hover();
    setField(next);
  };

  const submit = (): void => {
    sound.click();
    const settled = { ...names, [field]: finalName(name, fieldDefaults[field]) };
    setNames(settled);

    if (field === ENameField.Hero) setField(ENameField.Horse);
    else onConfirm({ playerName: settled[ENameField.Hero], horseName: settled[ENameField.Horse] });
  };

  const back = (): void => {
    sound.click();
    if (name.length > 0) erase();
    else if (field === ENameField.Horse) setField(ENameField.Hero);
    else onCancel();
  };

  const stepBack = (): void => {
    sound.click();
    if (field === ENameField.Horse) setField(ENameField.Hero);
    else onCancel();
  };

  const toggleShift = (): void => {
    sound.click();
    setUpper(!upper);
  };

  const press = (key: TNameKey): void => {
    if (key.action === ENameKeyAction.Done) {
      submit();
      return;
    }

    if (key.action === ENameKeyAction.Shift) {
      toggleShift();
      return;
    }

    sound.click();
    if (key.action === ENameKeyAction.Type) type(upper ? key.label.toUpperCase() : key.label);
    else if (key.action === ENameKeyAction.Space) type(" ");
    else if (key.action === ENameKeyAction.Delete) erase();
    else if (key.action === ENameKeyAction.Cancel) onCancel();
  };

  const hover = (next: TNameCursor): void => {
    if (next.row === cursor.row && next.column === cursor.column) return;

    sound.hover();
    setCursor(next);
  };

  const moveRow = (delta: number): void => {
    const current = nameKeys[cursor.row] ?? [];
    const center = keyOffset(current, cursor.column) + (current[cursor.column]?.span ?? 0) / 2;
    const row = wrapIndex(cursor.row + delta, nameKeys.length);
    hover({ row, column: keyAt(nameKeys[row] ?? [], center) });
  };

  const moveColumn = (delta: number): void => {
    const count = nameKeys[cursor.row]?.length ?? 0;
    hover({ row: cursor.row, column: wrapIndex(cursor.column + delta, count) });
  };

  useEffect(() => {
    if (editing) return;

    const onKeyDown = (event: KeyboardEvent): void => {
      if (event.key.length !== 1 || !nameCharacters.test(event.key)) return;

      setEditing(true);
      type(event.shiftKey ? event.key.toUpperCase() : event.key.toLowerCase());
    };

    window.addEventListener("keydown", onKeyDown);

    return () => window.removeEventListener("keydown", onKeyDown);
  });

  useMenuKeys(
    true,
    (key) => {
      if (editing) return;

      if (key === EMenuKey.Up) moveRow(-1);
      else if (key === EMenuKey.Down) moveRow(1);
      else if (key === EMenuKey.Left) moveColumn(-1);
      else if (key === EMenuKey.Right) moveColumn(1);
      else if (key === EMenuKey.Back) back();
      else if (key === EMenuKey.Extra) toggleShift();
      else if (key === EMenuKey.Confirm) {
        const pressed = nameKeys[cursor.row]?.[cursor.column];
        if (pressed) press(pressed);
      }
    },
    EKeyLayer.Dialog,
  );

  const doneLabel = field === ENameField.Hero ? "Next" : "Start";

  return (
    <box className="nameEntryShade" style={{ width: screen.width, height: screen.height }} onClick={(event) => event.stopPropagation()}>
      <box className="nameEntry" style={{ width: screen.width, height: screen.height }}>
        <Panel box={layout.panel} title="New Game">
          {nameFields.map((entry) => (
            <NameField
              key={entry}
              box={layout.fields[entry]}
              labelFont={layout.fieldLabelFont}
              font={layout.fieldFont}
              label={fieldLabels[entry]}
              value={names[entry]}
              active={field === entry}
              editing={editing && field === entry}
              focusOnSelect={layout.focusOnSelect}
              onSelect={() => selectField(entry)}
              onFocus={() => {
                setField(entry);
                setEditing(true);
              }}
              onBlur={() => {
                if (field === entry) setEditing(false);
              }}
              onType={type}
              onErase={erase}
              onSubmit={submit}
            />
          ))}
          {layout.showKeyboard && <NameKeyboard layout={layout} cursor={cursor} upper={upper} doneLabel={doneLabel} onHover={hover} onPress={press} />}
          {layout.showLegend && (
            <box className="nameEntryLegend" style={layout.legend}>
              {legend.map((entry) => (
                <box key={entry.label} className="nameEntryLegendItem" style={{ marginLeft: px(24) }} onClick={() => pressMenuKey(entry.key)}>
                  <PromptGlyph action={entry.key} size={layout.glyph} />
                  <text className="nameEntryLegendText" style={{ fontSize: layout.legendFont, marginLeft: px(8) }}>
                    {entry.label}
                  </text>
                </box>
              ))}
            </box>
          )}
          {layout.hint && (
            <box className="nameEntryHint" style={layout.hint}>
              <text className="nameEntryHintText" style={{ fontSize: layout.hintFont, width: layout.hint.width }}>
                Tap a name to change it
              </text>
            </box>
          )}
          {layout.actions && (
            <box className="nameEntryActions" style={layout.actions}>
              <FrameButton width={layout.actionWidth} height={layout.actionHeight} font={layout.actionFont} label="Back" selected={false} onPress={stepBack} />
              <FrameButton width={layout.actionWidth} height={layout.actionHeight} font={layout.actionFont} label={doneLabel} selected onPress={submit} />
            </box>
          )}
        </Panel>
      </box>
    </box>
  );
}
