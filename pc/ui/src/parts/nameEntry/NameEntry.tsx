import { useEffect, useState } from "react";
import { EKeyLayer, EMenuKey } from "@/types/input";
import type { TLegendEntry } from "@/types/input";
import { ENameField, ENameKeyAction } from "@/types/nameEntry";
import type { TNameCursor, TNameKey, TNameValues } from "@/types/nameEntry";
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
import { nameRules } from "./nameRules";
import "./nameEntry.css";

const legend: readonly TLegendEntry[] = [
  { key: EMenuKey.Confirm, label: "Select" },
  { key: EMenuKey.Back, label: "Delete" },
  { key: EMenuKey.Extra, label: "Shift" },
];

export interface INameEntryProps {
  title: string;
  fields: readonly ENameField[];
  defaults?: Partial<TNameValues>;
  lastLabel: string;
  problem?: (field: ENameField, value: string) => string | null;
  onConfirm: (names: TNameValues) => void;
  onCancel: () => void;
}

export function NameEntry({ title, fields, defaults, lastLabel, problem, onConfirm, onCancel }: INameEntryProps) {
  const ui = useUiScale();
  const { screen, px } = ui;
  const sound = useUiSound();
  const layout = nameEntryLayout(ui, fields);
  const fallback = (entry: ENameField): string => defaults?.[entry] ?? nameRules[entry].fallback;
  const [names, setNames] = useState<TNameValues>(() => ({
    [ENameField.Hero]: fallback(ENameField.Hero),
    [ENameField.Horse]: fallback(ENameField.Horse),
    [ENameField.File]: fallback(ENameField.File),
  }));
  const [field, setField] = useState(fields[0] ?? ENameField.Hero);
  const [editing, setEditing] = useState(false);
  const [upper, setUpper] = useState(false);
  const [cursor, setCursor] = useState<TNameCursor>({ row: 0, column: 0 });

  const name = names[field];
  const rule = nameRules[field];
  const fieldIndex = fields.indexOf(field);
  const previousField = fields[fieldIndex - 1];
  const nextField = fields[fieldIndex + 1];

  const updateName = (change: (value: string) => string): void => setNames((current) => ({ ...current, [field]: change(current[field]) }));

  const type = (text: string): void => {
    if (name.length === 0) setUpper(false);
    updateName((value) => appendName(value, text, rule));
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
    const settled = { ...names, [field]: finalName(name, fallback(field)) };
    if (problem?.(field, settled[field])) return;

    setNames(settled);

    if (nextField !== undefined) setField(nextField);
    else onConfirm(settled);
  };

  const back = (): void => {
    sound.click();
    if (name.length > 0) erase();
    else if (previousField !== undefined) setField(previousField);
    else onCancel();
  };

  const stepBack = (): void => {
    sound.click();
    if (previousField !== undefined) setField(previousField);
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
      if (event.key.length !== 1 || event.key === " " || !rule.characters.test(event.key)) return;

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

  const doneLabel = nextField !== undefined ? "Next" : lastLabel;

  return (
    <box className="nameEntryShade" style={{ width: screen.width, height: screen.height }} onClick={(event) => event.stopPropagation()}>
      <box className="nameEntry" style={{ width: screen.width, height: screen.height }}>
        <Panel box={layout.panel} title={title}>
          {fields.map((entry) => (
            <NameField
              key={entry}
              box={layout.fields[entry]}
              labelFont={layout.fieldLabelFont}
              font={layout.fieldFont}
              label={nameRules[entry].label}
              maxLength={nameRules[entry].maxLength}
              problem={problem?.(entry, names[entry]) ?? null}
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
          {layout.showKeyboard && <NameKeyboard layout={layout} rows={nameKeys} cursor={cursor} upper={upper} doneLabel={doneLabel} onHover={hover} onPress={press} />}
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
