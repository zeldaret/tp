import { EFormFactor } from "@/types/engine";
import { EMenuKey } from "@/types/input";
import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import { GoldFrameArcs } from "@/components/buttons/GoldFrameArcs";
import { GoldFrameSkin } from "@/components/buttons/GoldFrameSkin";
import { PromptGlyph } from "@/components/buttons/PromptGlyph";
import "./tabBar.css";

export interface ITabBarProps {
  box: TBox;
  font: number;
  labels: readonly string[];
  selectedIndex: number;
  focused: boolean;
  onSelect: (index: number) => void;
}

export function TabBar({ box, font, labels, selectedIndex, focused, onSelect }: ITabBarProps) {
  const { scale, px, formFactor } = useUiScale();
  const showGlyphs = formFactor !== EFormFactor.Phone;
  const gap = px(8);
  const glyphSize = Math.round(Math.min(box.height * 0.62, px(34)));
  const glyphBox = Math.round(glyphSize * 1.8);
  const count = Math.max(1, labels.length);
  const tabsWidth = showGlyphs ? box.width - glyphBox * 2 - gap * 2 : box.width;
  const tabWidth = Math.floor((tabsWidth - gap * (count - 1)) / count);
  const frameScale = scale * 0.6;

  return (
    <box className="tabBar" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      {showGlyphs && (
        <box className="tabBarGlyph" style={{ width: glyphBox, marginRight: gap }}>
          <PromptGlyph action={EMenuKey.Prev} size={glyphSize} />
        </box>
      )}
      {labels.map((label, tabIndex) => {
        const selected = tabIndex === selectedIndex;

        return (
          <box
            key={label}
            className="tabBarTab"
            style={{ width: tabWidth, height: box.height, marginRight: tabIndex < count - 1 ? gap : 0 }}
            onClick={() => onSelect(tabIndex)}
          >
            <GoldFrameSkin width={tabWidth} height={box.height} scale={frameScale} lit={selected} danger={false} slate={false} />
            <text className={selected ? "tabBarLabel tabBarLabelOn" : "tabBarLabel"} style={{ fontSize: font }}>
              {label}
            </text>
            {selected && focused && <GoldFrameArcs scale={frameScale} color="#e8c15a" />}
          </box>
        );
      })}
      {showGlyphs && (
        <box className="tabBarGlyph" style={{ width: glyphBox, marginLeft: gap }}>
          <PromptGlyph action={EMenuKey.Next} size={glyphSize} />
        </box>
      )}
    </box>
  );
}
