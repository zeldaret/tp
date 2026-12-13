import { useEffect, useRef } from "react";
import { setFocus } from "creact";
import type { CrNodeHandle } from "creact";
import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { nameMaxLength } from "./nameRules";
import "./nameField.css";

const submitKeys: ReadonlySet<string> = new Set(["Return", "Enter", "KeypadEnter"]);

export interface INameFieldProps {
  box: TBox;
  labelFont: number;
  font: number;
  label: string;
  value: string;
  active: boolean;
  editing: boolean;
  focusOnSelect: boolean;
  onSelect: () => void;
  onFocus: () => void;
  onBlur: () => void;
  onType: (text: string) => void;
  onErase: () => void;
  onSubmit: () => void;
}

export function NameField({ box, labelFont, font, label, value, active, editing, focusOnSelect, onSelect, onFocus, onBlur, onType, onErase, onSubmit }: INameFieldProps) {
  const { px } = useUiScale();
  const inputRef = useRef<CrNodeHandle>(null);

  useEffect(() => {
    if (editing) setFocus(inputRef.current);
  }, [editing]);

  const className = editing ? "nameField nameFieldEditing" : active ? "nameField nameFieldActive" : "nameField";

  return (
    <box
      className={className}
      style={{ ...box, paddingLeft: px(20), paddingRight: px(20), paddingTop: px(10), paddingBottom: px(10), borderRadius: px(10) }}
      onClick={() => {
        onSelect();
        if (focusOnSelect || active) setFocus(inputRef.current);
      }}
    >
      <box className="nameFieldHeader">
        <text className={active ? "nameFieldLabel nameFieldLabelOn" : "nameFieldLabel"} style={{ fontSize: labelFont }}>
          {label}
        </text>
        <text className="nameFieldCount" style={{ fontSize: labelFont }}>
          {`${value.length}/${nameMaxLength}`}
        </text>
      </box>
      <textinput
        ref={inputRef}
        className={focusOnSelect ? "nameFieldInput" : "nameFieldInput nameFieldInputPassive"}
        value={value}
        caretPos={value.length}
        focused={editing}
        style={{ fontSize: font, color: "#fbf3dc", width: "100%", flexGrow: 1 }}
        onFocus={onFocus}
        onBlur={onBlur}
        onTextInput={(event) => onType(event.text)}
        onKeyDown={(event) => {
          if (event.key === "Backspace") onErase();
          else if (submitKeys.has(event.key)) onSubmit();
          else if (event.key === "Escape") setFocus(null);
        }}
      />
    </box>
  );
}
