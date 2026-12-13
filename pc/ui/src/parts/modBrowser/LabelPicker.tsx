import type { TBox } from "@/types/layout";
import type { TFilterOption } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import "./labelPicker.css";

export interface ILabelPickerProps {
  box: TBox;
  font: number;
  chipHeight: number;
  chipRadius: number;
  labels: readonly TFilterOption[];
  selected: readonly string[];
  focus: number;
  onHover: (index: number) => void;
  onToggle: (slug: string) => void;
}

export function LabelPicker({ box, font, chipHeight, chipRadius, labels, selected, focus, onHover, onToggle }: ILabelPickerProps) {
  const { px } = useUiScale();

  return (
    <box className="labelPicker" style={{ left: box.left, top: box.top, width: box.width, padding: px(20), borderRadius: px(12) }}>
      <text className="labelPickerTitle" style={{ fontSize: font }}>
        LABELS
      </text>
      <text className="labelPickerHint" style={{ fontSize: Math.round(font * 0.82), marginTop: px(4), marginBottom: px(14) }}>
        Mods must have every label you pick.
      </text>
      <box className="labelPickerChips" style={{ gap: px(10) }}>
        {labels.map((label, index) => {
          const on = selected.includes(label.slug);
          const className = ["labelPickerChip", on && "labelPickerChipOn", focus === index && "labelPickerChipFocused"].filter(Boolean).join(" ");

          return (
            <box
              key={label.slug}
              className={className}
              style={{ height: chipHeight, paddingLeft: px(14), paddingRight: px(14), borderRadius: chipRadius }}
              onPointerEnter={() => onHover(index)}
              onClick={() => onToggle(label.slug)}
            >
              <text className={on ? "labelPickerName labelPickerNameOn" : "labelPickerName"} style={{ fontSize: Math.round(font * 0.86) }}>
                {label.name}
              </text>
              <text className="labelPickerCount" style={{ fontSize: Math.round(font * 0.72), marginLeft: px(6) }}>
                {String(label.modCount)}
              </text>
            </box>
          );
        })}
      </box>
    </box>
  );
}
