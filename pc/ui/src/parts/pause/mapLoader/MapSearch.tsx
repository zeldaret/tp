import { useRef, useState } from "react";
import { setFocus } from "@getcreact/creact";
import type { CrElement } from "@getcreact/creact";
import { EKeyLayer } from "@/types/input";
import type { TBox } from "@/types/layout";
import { useMenuKeys, useUiScale } from "@/hooks";
import "./mapSearch.css";

export interface IMapSearchProps {
  box: TBox;
  value: string;
  placeholder: string;
  font: number;
  onChange: (value: string) => void;
}

export function MapSearch({ box, value, placeholder, font, onChange }: IMapSearchProps) {
  const { px } = useUiScale();
  const inputRef = useRef<CrElement>(null);
  const [focused, setFocused] = useState(false);

  useMenuKeys(focused, () => {}, EKeyLayer.Dialog);

  return (
    <box
      className={focused ? "mapSearch mapSearchFocused" : "mapSearch"}
      style={{ ...box, paddingLeft: px(14), paddingRight: px(14), borderRadius: px(6) }}
      onClick={() => setFocus(inputRef.current)}
    >
      <textinput
        ref={inputRef}
        className="mapSearchInput"
        value={value}
        caretPos={value.length}
        placeholder={placeholder}
        placeholderColor="rgba(140, 130, 110, 0.9)"
        focused={focused}
        style={{ fontSize: font, color: "#fbf3dc", width: "100%", height: "100%" }}
        onFocus={() => setFocused(true)}
        onBlur={() => setFocused(false)}
        onTextInput={(event) => onChange(value + event.text)}
        onKeyDown={(event) => {
          if (event.key === "Backspace") {
            event.preventDefault();
            onChange(value.slice(0, -1));
          } else if (event.key === "Escape" && value) onChange("");
          else if (event.key === "Escape") setFocus(null);
        }}
      />
    </box>
  );
}
