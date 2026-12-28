import type { TPauseEntry, TPauseLayout } from "@/types/pause";
import { useUiScale } from "@/hooks";
import { Panel } from "@/components/panels/Panel";
import { panelBody } from "@/utils/panels/panelBody";
import { PauseSlab } from "./PauseSlab";
import "./pauseMorePanel.css";

const staggerMS = 60;

export interface IPauseMorePanelProps {
  layout: TPauseLayout;
  items: readonly TPauseEntry[];
  focus: number | null;
  onHover: (index: number) => void;
  onPress: (index: number) => void;
}

export function PauseMorePanel({ layout, items, focus, onHover, onPress }: IPauseMorePanelProps) {
  const ui = useUiScale();
  const { more, moreSlab, moreGap, slabFont, hintFont } = layout;
  const body = panelBody(ui, more, true);
  const count = items.length;
  const height = Math.min(moreSlab, Math.floor((body.height - moreGap * (count - 1)) / count));

  return (
    <box className="pauseMorePanel" onClick={(event) => event.stopPropagation()}>
      <Panel box={more} title="More">
        {items.map((entry, index) => (
          <PauseSlab
            key={entry.key}
            entry={entry}
            box={{ left: 0, top: index * (height + moreGap), width: body.width, height }}
            font={slabFont}
            selected={focus === index}
            delay={staggerMS + index * staggerMS}
            hintFont={hintFont}
            onHover={() => onHover(index)}
            onPress={() => onPress(index)}
          />
        ))}
      </Panel>
    </box>
  );
}
