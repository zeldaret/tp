import { ESound } from "@/types/bridge";
import { EMenuItem, EMenuZone } from "@/types/mainMenu";
import type { TMenuEntry } from "@/types/mainMenu";
import { useUiScale } from "@/hooks";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import { TitlePlate } from "@/components/panels/TitlePlate";
import { MenuSlab } from "@/parts/mainMenu/buttons/MenuSlab";
import { morePanelLayout } from "@/parts/mainMenu/layout/morePanelLayout";
import "./morePanel.css";

export const morePanelItems: readonly TMenuEntry[] = [
  { key: EMenuItem.Screenshots, label: "Screenshots", hint: "Browse and manage captured screenshots" },
  { key: EMenuItem.Updates, label: "Check for Updates", hint: "See what's new and update the game" },
];

export function MorePanel() {
  const { moreOpen, closeMore } = useMenu();
  const ui = useUiScale();
  const { px } = ui;
  if (!moreOpen) return null;

  const layout = morePanelLayout(ui);
  const { width, height } = layout.panel;
  const pad = layout.pad;
  const plateWidth = px(200);
  const plateHeight = px(54);
  const inset = px(8);
  const crestSize = layout.crestSize;

  return (
    <box
      className="morePanel"
      style={{ left: layout.panel.left, top: layout.panel.top, width, height }}
      onClick={(event) => event.stopPropagation()}
    >
      <box
        className="morePanelFrame"
        style={{
          width,
          height,
          borderRadius: px(16),
          borderWidth: Math.max(1, px(2)),
        }}
      >
        <box
          className="morePanelInner"
          style={{
            left: inset,
            top: inset,
            width: width - inset * 2,
            height: height - inset * 2,
            borderRadius: px(11),
          }}
        />
        <image
          className="morePanelCrest"
          src="images/wolf.png"
          style={{ width: crestSize, height: crestSize, right: px(36), bottom: px(28) }}
        />
      </box>
      <box
        className="morePanelTitle"
        style={{ left: 0, top: -Math.round(plateHeight / 2), width: plateWidth + pad, height: plateHeight }}
        onClick={() => closeMore(ESound.Click)}
      >
        <TitlePlate box={{ left: pad, top: 0, width: plateWidth, height: plateHeight }} title="More" />
      </box>
      <box className="morePanelSlabs" style={{ left: pad, top: layout.slabTop, gap: layout.slabGap }}>
        {morePanelItems.map((entry, i) => (
          <MenuSlab
            key={entry.key}
            entry={entry}
            zone={EMenuZone.More}
            index={i}
            width={width - pad * 2}
            height={layout.slabHeight}
            delay={120 + i * 70}
            showHint
          />
        ))}
      </box>
    </box>
  );
}
