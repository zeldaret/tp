import { ESound } from "@/types/bridge";
import { EMenuItem, EMenuZone } from "@/types/mainMenu";
import type { TMenuEntry } from "@/types/mainMenu";
import { useUiScale } from "@/hooks";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import { TitlePlate } from "@/components/panels/TitlePlate";
import { MenuSlab } from "@/parts/mainMenu/buttons/MenuSlab";
import "./morePanel.css";

export const morePanelItems: readonly TMenuEntry[] = [
  { key: EMenuItem.Screenshots, label: "Screenshots", hint: "Browse and manage captured screenshots" },
  { key: EMenuItem.Updates, label: "Check for Updates", hint: "See what's new and update the game" },
];

export function MorePanel() {
  const { moreOpen, closeMore } = useMenu();
  const { px } = useUiScale();
  if (!moreOpen) return null;

  const width = px(640);
  const height = px(440);
  const pad = px(40);
  const plateWidth = px(200);
  const plateHeight = px(54);
  const inset = px(8);
  const crestSize = px(150);

  return (
    <box className="morePanel" style={{ left: px(685), top: px(28), width, height }} onClick={(event) => event.stopPropagation()}>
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
      <box className="morePanelSlabs" style={{ left: pad, top: px(70), gap: px(22) }}>
        {morePanelItems.map((entry, i) => (
          <MenuSlab
            key={entry.key}
            entry={entry}
            zone={EMenuZone.More}
            index={i}
            width={width - pad * 2}
            height={px(112)}
            delay={120 + i * 70}
            showHint
          />
        ))}
      </box>
    </box>
  );
}
