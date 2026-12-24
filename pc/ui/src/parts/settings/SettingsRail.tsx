import { useState } from "react";
import type { CrElement } from "@getcreact/creact";
import type { TSettingsRailNav } from "@/types/settings";
import { SettingsRailTab } from "./SettingsRailTab";
import "./settingsRail.css";

export interface ISettingsRailProps {
  layout: TSettingsRailNav;
  labels: readonly string[];
  selectedIndex: number;
  focused: boolean;
  onSelect: (index: number) => void;
}

export function SettingsRail({ layout, labels, selectedIndex, focused, onSelect }: ISettingsRailProps) {
  const [view, setView] = useState<CrElement | null>(null);
  const { box } = layout;

  return (
    <box className="settingsRail" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <box className="settingsRailView" style={{ width: box.width, height: box.height }} ref={setView}>
        <box className="settingsRailContent" style={{ width: box.width, gap: layout.tabGap }}>
          {labels.map((label, tabIndex) => (
            <SettingsRailTab
              key={label}
              label={label}
              width={box.width}
              height={layout.tabHeight}
              font={layout.font}
              selected={tabIndex === selectedIndex}
              focused={focused}
              view={view}
              onSelect={() => onSelect(tabIndex)}
            />
          ))}
        </box>
      </box>
    </box>
  );
}
