import type { TBox } from "@/types/layout";
import { ERelicItem } from "@/types/icons";
import type { TSaveSlot } from "@/types/saves";
import { useUiScale } from "@/hooks";
import { ConcaveFrame } from "@/components/panels/ConcaveFrame";
import { ItemIcon } from "@/components/saves/ItemIcon";
import { CollectModelView } from "./CollectModelView";
import { GearGrid } from "./GearGrid";
import { QuestFrame } from "./QuestFrame";
import "./questLogPanel.css";

export interface IQuestLogPanelProps {
  box: TBox;
  slot: TSaveSlot;
}

export function QuestLogPanel({ box, slot }: IQuestLogPanelProps) {
  const { px } = useUiScale();
  const width = Math.min(box.width, px(860));
  const frame = { left: box.left + Math.round((box.width - width) / 2), top: box.top, width, height: box.height };
  const innerWidth = width - px(24) - 4;
  const innerHeight = box.height - px(24) - 4;
  const tagWidth = px(176);
  const tagHeight = px(58);
  const pad = px(20);
  const gap = px(22);
  const cell = Math.round((innerHeight - pad * 2 - gap * 2) / 3);
  const showLeft = pad + cell * 3 + gap * 2;
  const showWidth = innerWidth - showLeft;
  const model = Math.round(Math.min(showWidth * 0.8, innerHeight * 0.86));

  return (
    <QuestFrame box={frame}>
      <box className="questLogPanelGrid" style={{ left: pad, top: pad }}>
        <GearGrid slot={slot} cell={cell} gap={gap} />
      </box>
      <box className="questLogPanelShowcase" style={{ left: showLeft, top: 0, width: showWidth, height: innerHeight }}>
        <box className="questLogPanelGlow" style={{ width: showWidth, height: innerHeight }} />
        <box className="questLogPanelFade" style={{ width: Math.round(showWidth * 0.3), height: innerHeight }} />
        {slot.collectModel && <CollectModelView model={slot.collectModel} size={model} />}
        <box className="questLogPanelTag" style={{ right: px(20), bottom: px(20), width: tagWidth, height: tagHeight }}>
          <ConcaveFrame width={tagWidth} height={tagHeight} radius={px(8)} fill="rgba(0, 0, 0, 0.92)" stroke="#e2dccb" strokeWidth={2} />
          <ItemIcon item={ERelicItem.PoeSoul} size={px(44)} />
          <text className="questLogPanelCount" style={{ fontSize: px(28), marginLeft: px(8) }}>
            {`${slot.poeSouls}/60`}
          </text>
        </box>
      </box>
    </QuestFrame>
  );
}
