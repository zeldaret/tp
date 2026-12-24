import type { CrElement } from "@getcreact/creact";
import type { TFilterOption } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import { useScrollIntoView } from "@/hooks/lists/useScrollIntoView";
import "./categoryRailItem.css";

export interface ICategoryRailItemProps {
  category: TFilterOption;
  width: number;
  height: number;
  font: number;
  active: boolean;
  focused: boolean;
  view: CrElement | null;
  onHover: () => void;
  onSelect: () => void;
}

export function CategoryRailItem({ category, width, height, font, active, focused, view, onHover, onSelect }: ICategoryRailItemProps) {
  const { px } = useUiScale();
  const scrollRef = useScrollIntoView(focused, view);
  const className = ["categoryRailItem", active && "categoryRailItemActive", focused && "categoryRailItemFocused"].filter(Boolean).join(" ");

  return (
    <box
      ref={scrollRef}
      className={className}
      style={{ width, height, paddingLeft: px(18), paddingRight: px(18) }}
      onPointerEnter={onHover}
      onClick={onSelect}
    >
      <text className={active ? "categoryRailName categoryRailNameActive" : "categoryRailName"} style={{ fontSize: font }}>
        {category.name}
      </text>
      <text className={active ? "categoryRailCount categoryRailCountActive" : "categoryRailCount"} style={{ fontSize: Math.round(font * 0.8), marginLeft: px(10) }}>
        {String(category.modCount)}
      </text>
    </box>
  );
}
