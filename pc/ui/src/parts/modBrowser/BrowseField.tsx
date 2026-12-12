import { useEffect, useRef, useState } from "react";
import { setFocus } from "creact";
import type { CrNodeHandle } from "creact";
import { EKeyLayer } from "@/types/input";
import type { TBox } from "@/types/layout";
import { useMenuKeys, useUiScale } from "@/hooks";
import "./browseField.css";

const submitKeys: ReadonlySet<string> = new Set(["Return", "Enter", "KeypadEnter"]);

export interface IBrowseFieldProps {
  box: TBox;
  font: number;
  value: string;
  placeholder: string;
  selected: boolean;
  editing: boolean;
  onChange: (value: string) => void;
  onSubmit: () => void;
  onHover: () => void;
  onEditEnd: () => void;
}

export function BrowseField({ box, font, value, placeholder, selected, editing, onChange, onSubmit, onHover, onEditEnd }: IBrowseFieldProps) {
  const { px } = useUiScale();
  const inputRef = useRef<CrNodeHandle>(null);
  const [focused, setFocused] = useState(false);

  useMenuKeys(focused, () => {}, EKeyLayer.Dialog);

  useEffect(() => {
    if (editing) setFocus(inputRef.current);
  }, [editing]);

  const className = focused ? "browseField browseFieldFocused" : selected ? "browseField browseFieldSelected" : "browseField";

  return (
    <box
      className={className}
      style={{ ...box, paddingLeft: px(18), paddingRight: px(18), borderRadius: px(12) }}
      onPointerEnter={onHover}
      onClick={() => setFocus(inputRef.current)}
    >
      <textinput
        ref={inputRef}
        className="browseFieldInput"
        value={value}
        caretPos={value.length}
        placeholder={placeholder}
        placeholderColor="rgba(140, 130, 110, 0.9)"
        focused={focused}
        style={{ fontSize: font, color: "#fbf3dc", width: "100%", height: "100%" }}
        onFocus={() => setFocused(true)}
        onBlur={() => {
          setFocused(false);
          onEditEnd();
        }}
        onTextInput={(event) => onChange(value + event.text)}
        onKeyDown={(event) => {
          if (event.key === "Backspace") onChange(value.slice(0, -1));
          else if (submitKeys.has(event.key)) {
            onSubmit();
            setFocus(null);
          } else if (event.key === "Escape") setFocus(null);
        }}
      />
    </box>
  );
}
