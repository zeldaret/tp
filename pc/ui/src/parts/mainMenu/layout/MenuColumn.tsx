import { EMenuItem, EMenuZone } from "@/types/mainMenu";
import { useReadyAfter, useUiScale } from "@/hooks";
import { ContinueCard } from "@/parts/mainMenu/buttons/ContinueCard";
import { MenuSlab } from "@/parts/mainMenu/buttons/MenuSlab";
import { MorePanel } from "@/parts/mainMenu/panels/MorePanel";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import "./menuColumn.css";

export const openDelayMS = 820;
export const stagger = 70;
const introMS = openDelayMS + 1200;
const oppacity = 0.62;

export function MenuColumn() {
  const { intro, items, moreOpen } = useMenu();
  const { px } = useUiScale();
  const introDone = useReadyAfter(introMS);

  const [first, ...rest] = items;
  const width = px(1040);
  const shift = moreOpen ? px(-400) : 0;
  const openDelay = intro ? openDelayMS : 0;
  const slabDelay = introDone ? 0 : openDelay;
  const slabStagger = intro ? stagger : 0;

  return (
    <box className="menuColumn" style={{ top: px(112), bottom: px(168) }}>
      <box className="menuColumnAnchor">
        <box className="menuColumnStack" style={{ transform: `translateX(${shift}px)`, opacity: moreOpen ? oppacity : 1 }}>
          {first?.key === EMenuItem.Continue && <ContinueCard delay={openDelay} width={width} height={px(176)} />}
          {first && first.key !== EMenuItem.Continue && (
            <MenuSlab
              entry={first}
              zone={EMenuZone.Main}
              index={0}
              width={width}
              height={px(176)}
              delay={openDelay}
              large
              showHint
            />
          )}
          <box className="menuColumnSlabs" style={{ marginTop: px(22), gap: px(14) }}>
            {rest.map((entry, i) => (
              <MenuSlab
                key={entry.key}
                entry={entry}
                zone={EMenuZone.Main}
                index={i + 1}
                width={width}
                height={px(72)}
                delay={slabDelay + slabStagger * (i + 1)}
              />
            ))}
          </box>
        </box>
        <MorePanel />
      </box>
    </box>
  );
}
