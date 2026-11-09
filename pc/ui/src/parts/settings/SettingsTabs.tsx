import { EMenuKey } from "@/types/input";
import type { TBox } from "@/types/layout";
import type { TSettingsCategory } from "@/types/settings";
import { useUiScale } from "@/hooks";
import { GoldFrameArcs } from "@/components/buttons/GoldFrameArcs";
import { GoldFrameSkin } from "@/components/buttons/GoldFrameSkin";
import { PromptGlyph } from "@/components/buttons/PromptGlyph";
import "./settingsTabs.css";

export interface ISettingsTabsProps {
  box: TBox;
  font: number;
  categories: readonly TSettingsCategory[];
  selectedIndex: number;
  focused: boolean;
  onSelect: (index: number) => void;
}

export function SettingsTabs({ box, font, categories, selectedIndex, focused, onSelect }: ISettingsTabsProps) {
  const { scale, px } = useUiScale();
  const gap = px(8);
  const glyphSize = Math.round(Math.min(box.height * 0.62, px(34)));
  const glyphBox = Math.round(glyphSize * 1.8);
  const count = Math.max(1, categories.length);
  const tabsWidth = box.width - glyphBox * 2 - gap * 2;
  const tabWidth = Math.floor((tabsWidth - gap * (count - 1)) / count);
  const frameScale = scale * 0.6;

  return (
    <box className="settingsTabs" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <box className="settingsTabsGlyph" style={{ width: glyphBox, marginRight: gap }}>
        <PromptGlyph action={EMenuKey.Prev} size={glyphSize} />
      </box>
      {categories.map((category, tabIndex) => {
        const selected = tabIndex === selectedIndex;

        return (
          <box
            key={category.label}
            className="settingsTab"
            style={{ width: tabWidth, height: box.height, marginRight: tabIndex < count - 1 ? gap : 0 }}
            onClick={() => onSelect(tabIndex)}
          >
            <GoldFrameSkin width={tabWidth} height={box.height} scale={frameScale} lit={selected} danger={false} slate={false} />
            <text className={selected ? "settingsTabLabel settingsTabLabelOn" : "settingsTabLabel"} style={{ fontSize: font }}>
              {category.label}
            </text>
            {selected && focused && <GoldFrameArcs scale={frameScale} color="#e8c15a" />}
          </box>
        );
      })}
      <box className="settingsTabsGlyph" style={{ width: glyphBox, marginLeft: gap }}>
        <PromptGlyph action={EMenuKey.Next} size={glyphSize} />
      </box>
    </box>
  );
}
