import { useEffect, useRef } from "react";
import { setFocus } from "@getcreact/creact";
import type { CrElement } from "@getcreact/creact";
import type { EReportField, TReportText } from "@/types/report";
import { useUiScale } from "@/hooks";
import { reportFieldRules } from "./reportFieldRules";
import "./reportField.css";

export interface IReportFieldProps {
  name: EReportField;
  width: number;
  height: number;
  font: number;
  placeholder: string;
  text: TReportText;
  selected: boolean;
  onHover: () => void;
}

export function ReportField({ name, width, height, font, placeholder, text, selected, onHover }: IReportFieldProps) {
  const { px } = useUiScale();
  const inputRef = useRef<CrElement>(null);
  const { limit, multiline } = reportFieldRules[name];
  const typing = text.typing === name;
  const lineHeight = Math.max(1, px(typing ? 2 : 1));
  const paddingX = px(20);
  const paddingY = multiline ? px(12) : 0;

  useEffect(() => {
    if (typing) setFocus(inputRef.current);
  }, [typing]);

  const lineClass = typing ? "reportFieldLine reportFieldLineTyping" : selected ? "reportFieldLine reportFieldLineOn" : "reportFieldLine";

  const fieldClass = typing ? "reportField reportFieldTyping" : selected ? "reportField reportFieldOn" : "reportField";

  return (
    <box className={fieldClass} style={{ width, height, borderRadius: px(6) }} onPointerEnter={onHover}>
      <textinput
        ref={inputRef}
        className="reportFieldInput"
        value={text.texts[name]}
        placeholder={placeholder}
        placeholderColor="rgba(230, 220, 192, 0.5)"
        multiline={multiline}
        focused={typing}
        style={{
          width,
          height,
          paddingLeft: paddingX,
          paddingRight: paddingX,
          paddingTop: paddingY,
          paddingBottom: paddingY,
          fontSize: font,
          lineHeight: `${Math.round(font * 1.5)}px`,
          color: "#f4ecd2",
        }}
        onFocus={() => text.focus(name)}
        onBlur={() => text.blur(name)}
        onChange={(event) => text.change(name, event.value.slice(0, limit))}
        onKeyDown={(event) => {
          event.stopPropagation();
          if (event.key === "Escape" || (event.key === "Enter" && !multiline)) {
            event.preventDefault();
            setTimeout(() => setFocus(null), 0);
          }
        }}
      />
      <box className={lineClass} style={{ top: height - lineHeight, width, height: lineHeight }} />
    </box>
  );
}
