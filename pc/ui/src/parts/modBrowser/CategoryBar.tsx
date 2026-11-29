import type { TBox } from "@/types/layout";
import type { TFilterOption } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import "./categoryBar.css";

export interface ICategoryBarProps {
  box: TBox;
  font: number;
  categories: readonly TFilterOption[];
  selected: string;
  focus: number | null;
  onHover: (index: number) => void;
  onSelect: (slug: string) => void;
}

export function CategoryBar({ box, font, categories, selected, focus, onHover, onSelect }: ICategoryBarProps) {
  const { px } = useUiScale();

  return (
    <box className="categoryBar" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      {categories.map((category, index) => {
        const active = category.slug === selected;
        const className = ["categoryBarItem", active && "categoryBarItemActive", focus === index && "categoryBarItemFocused"].filter(Boolean).join(" ");

        return (
          <box
            key={category.slug || "all"}
            className={className}
            style={{ height: box.height, paddingLeft: px(12), paddingRight: px(12) }}
            onPointerEnter={() => onHover(index)}
            onClick={() => onSelect(category.slug)}
          >
            <text className={active ? "categoryBarName categoryBarNameActive" : "categoryBarName"} style={{ fontSize: font }}>
              {category.name}
            </text>
            <text className={active ? "categoryBarCount categoryBarCountActive" : "categoryBarCount"} style={{ fontSize: Math.round(font * 0.8), marginLeft: px(6) }}>
              {String(category.modCount)}
            </text>
          </box>
        );
      })}
    </box>
  );
}
