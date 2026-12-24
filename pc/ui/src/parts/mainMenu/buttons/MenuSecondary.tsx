import { EMenuItem, EMenuZone } from "@/types/mainMenu";
import type { TMenuEntry } from "@/types/mainMenu";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { useUiScale } from "@/hooks";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import { openDelayMS, stagger } from "@/parts/mainMenu/layout/MenuColumn";
import { menuSecondaryLayout } from "@/parts/mainMenu/layout/menuSecondaryLayout";
import "./menuSecondary.css";

const frameScale = 0.7;

export const BOTTOM_ITEMS: readonly TMenuEntry[] = [
  { key: EMenuItem.Classic, label: "Go to Classic Menu", hint: "Open the original game menu and start anew" },
  { key: EMenuItem.Quit, label: "Quit", hint: "Close the game", danger: true },
];

function labelColor(selected: boolean, danger: boolean): string {
  if (danger) return selected ? "#e79a88" : "#c07a6c"; // TODO needs to be in macros. but may also go into theming system

  return selected ? "#fbf3dc" : "#d9cfb2";
}

export function MenuSecondary() {
  const { intro, items, pressed, isFocused, hover, activate } = useMenu();
  const layout = menuSecondaryLayout(useUiScale(), items.length - 1);
  const { row } = layout;
  const delay = intro ? openDelayMS + stagger * (items.length + 1) : 0;

  return (
    <box className="menuSecondary" style={{ left: row.left, top: row.top, width: row.width, height: row.height, gap: layout.gap }}>
      {BOTTOM_ITEMS.map((entry, index) => {
        const selected = isFocused(EMenuZone.Bottom, index);
        const danger = entry.danger === true;

        return (
          <GoldSlab
            key={entry.key}
            width={layout.buttonWidth}
            height={layout.buttonHeight}
            selected={selected}
            pressed={pressed === entry.key}
            danger={danger}
            delay={delay}
            frameScale={frameScale}
            onHover={() => hover({ zone: EMenuZone.Bottom, index })}
            onPress={() => activate(entry)}
          >
            <text className="menuSecondaryLabel" style={{ fontSize: layout.font, color: labelColor(selected, danger) }}>
              {entry.label}
            </text>
          </GoldSlab>
        );
      })}
    </box>
  );
}
