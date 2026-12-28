import { EBugCategory } from "@/types/report";
import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { bugCategories } from "./bugCategories";
import "./categoryTabs.css";

export interface ICategoryTabsProps {
  box: TBox;
  font: number;
  picked: EBugCategory;
  focus: number | null;
  onHover: (index: number) => void;
  onPick: (category: EBugCategory) => void;
}

export function CategoryTabs({ box, font, picked, focus, onHover, onPick }: ICategoryTabsProps) {
  const { px } = useUiScale();
  const padding = px(16);

  return (
    <box className="categoryTabs" style={{ left: box.left - padding, top: box.top, width: box.width + padding * 2, height: box.height, gap: px(10) }}>
      {bugCategories.map(({ key, label }, index) => {
        const labelClass = focus === index ? "categoryTabLabel categoryTabLabelOn" : picked === key ? "categoryTabLabel categoryTabLabelPicked" : "categoryTabLabel";

        return (
          <box key={key} className="categoryTab" style={{ height: box.height, paddingLeft: padding, paddingRight: padding }} onPointerEnter={() => onHover(index)} onClick={() => onPick(key)}>
            <text className={labelClass} style={{ fontSize: font }}>
              {label}
            </text>
            <box className={picked === key ? "categoryTabLine categoryTabLinePicked" : "categoryTabLine"} style={{ height: Math.max(2, px(2)), marginTop: px(7) }} />
          </box>
        );
      })}
    </box>
  );
}
