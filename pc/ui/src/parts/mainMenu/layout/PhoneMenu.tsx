import { EMenuItem, EMenuZone } from "@/types/mainMenu";
import { useReadyAfter, useUiScale } from "@/hooks";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import { ContinueCard } from "@/parts/mainMenu/buttons/ContinueCard";
import { MenuSlab } from "@/parts/mainMenu/buttons/MenuSlab";
import { MorePanel } from "@/parts/mainMenu/panels/MorePanel";
import { openDelayMS, stagger } from "./MenuColumn";
import { phoneMenuLayout } from "./phoneMenuLayout";
import "./phoneMenu.css";

const introMS = openDelayMS + 1200;
const dimmedOpacity = 0.35;

export function PhoneMenu() {
  const { intro, items, moreOpen } = useMenu();
  const ui = useUiScale();
  const introDone = useReadyAfter(introMS);
  const [first, ...rest] = items;
  const layout = phoneMenuLayout(ui, rest.length);
  const { hero, slabs } = layout;
  const openDelay = intro ? openDelayMS : 0;
  const slabDelay = introDone ? 0 : openDelay;
  const slabStagger = intro ? stagger : 0;

  return (
    <>
      <box className="phoneMenu" style={{ opacity: moreOpen ? dimmedOpacity : 1 }}>
        <box className="phoneMenuHero" style={{ left: hero.left, top: hero.top }}>
          {first?.key === EMenuItem.Continue && <ContinueCard delay={openDelay} width={hero.width} height={hero.height} />}
          {first && first.key !== EMenuItem.Continue && (
            <MenuSlab
              entry={first}
              zone={EMenuZone.Main}
              index={0}
              width={hero.width}
              height={hero.height}
              delay={openDelay}
              large
              showHint
            />
          )}
        </box>
        <box className="phoneMenuSlabs" style={{ left: slabs.left, top: slabs.top, gap: layout.slabGap }}>
          {rest.map((entry, index) => (
            <MenuSlab
              key={entry.key}
              entry={entry}
              zone={EMenuZone.Main}
              index={index + 1}
              width={slabs.width}
              height={layout.slabHeight}
              delay={slabDelay + slabStagger * (index + 1)}
            />
          ))}
        </box>
      </box>
      <MorePanel />
    </>
  );
}
