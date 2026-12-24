import { useEffect, useRef } from "react";
import { setFocus } from "@getcreact/creact";
import type { CrElement } from "@getcreact/creact";
import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import "./nameField.css";

export interface INameFieldProps {
  box: TBox;
  labelFont: number;
  font: number;
  label: string;
  maxLength: number;
  problem: string | null;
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

export function NameField({ box, labelFont, font, label, maxLength, problem, value, active, editing, focusOnSelect, onSelect, onFocus, onBlur, onType, onErase, onSubmit }: INameFieldProps) {
  const { px } = useUiScale();
  const inputRef = useRef<CrElement>(null);

  useEffect(() => {
    if (editing) setFocus(inputRef.current);
  }, [editing]);

  const labelClass = problem ? "nameFieldLabel nameFieldLabelBad" : active ? "nameFieldLabel nameFieldLabelOn" : "nameFieldLabel";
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
        <text className={labelClass} style={{ fontSize: labelFont }}>
          {problem ?? label}
        </text>
        <text className="nameFieldCount" style={{ fontSize: labelFont }}>
          {`${value.length}/${maxLength}`}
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
          if (event.key === "Backspace") {
            event.preventDefault();
            onErase();
          } else if (event.key === "Enter") onSubmit();
          else if (event.key === "Escape") setFocus(null);
        }}
      />
    </box>
  );
}
