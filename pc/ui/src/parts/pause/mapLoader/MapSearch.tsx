import { useRef, useState } from "react";
import { setFocus } from "creact";
import type { CrNodeHandle } from "creact";
import { EKeyLayer } from "@/types/input";
import type { TBox } from "@/types/layout";
import { useMenuKeys, useUiScale } from "@/hooks";
import { useMapLoader } from "@/hooks/mapLoader/useMapLoader";
import "./mapSearch.css";

export interface IMapSearchProps {
  box: TBox;
}

export function MapSearch({ box }: IMapSearchProps) {
  const { px } = useUiScale();
  const { stages } = useMapLoader();
  const inputRef = useRef<CrNodeHandle>(null);
  const [focused, setFocused] = useState(false);

  useMenuKeys(focused, () => {}, EKeyLayer.Dialog);

  return (
    <box className={focused ? "mapSearch mapSearchFocused" : "mapSearch"} style={box} onClick={() => setFocus(inputRef.current)}>
      <textinput
        ref={inputRef}
        className="mapSearchInput"
        value={stages.query}
        caretPos={stages.query.length}
        placeholder="Search stages..."
        placeholderColor="rgba(140, 130, 110, 0.9)"
        focused={focused}
        style={{ fontSize: px(13), color: "#fffaea", width: "100%", height: "100%" }}
        onFocus={() => setFocused(true)}
        onBlur={() => setFocused(false)}
        onTextInput={(event) => stages.setQuery((query) => query + event.text)}
        onKeyDown={(event) => {
          if (event.key === "Backspace") stages.setQuery((query) => query.slice(0, -1));
          else if (event.key === "Escape" && stages.query) stages.setQuery("");
          else if (event.key === "Escape") setFocus(null);
        }}
      />
    </box>
  );
}
