import type { TBox } from "@/types/layout";
import type { TTexturePacks } from "@/types/texturePacks";
import { useUiScale } from "@/hooks";
import "./packsSummary.css";

export interface IPacksSummaryProps {
  box: TBox;
  packs: TTexturePacks;
}

export function PacksSummary({ box, packs }: IPacksSummaryProps) {
  const { px } = useUiScale();
  const font = px(18);
  const dot = Math.max(4, px(7));
  const count = packs.packs.length;

  return (
    <box className="packsSummary" style={{ left: box.left + px(8), top: box.top, height: box.height }}>
      <box className="packsSummaryDot" style={{ width: dot, height: dot, marginRight: px(12) }} />
      <text className="packsSummaryText" style={{ fontSize: font }}>
        {`${count} ${count === 1 ? "PACK" : "PACKS"}`}
      </text>
      <text className="packsSummaryDim" style={{ fontSize: font, marginLeft: px(16) }}>
        {packs.enabled ? "ACTIVE" : "TURNED OFF"}
      </text>
      {count > 0 && (
        <text className="packsSummaryDim" style={{ fontSize: font, marginLeft: px(16) }}>
          {`${packs.textureCount.toLocaleString("en-US")} TEXTURES`}
        </text>
      )}
      {count > 1 && (
        <text className="packsSummaryDim" style={{ fontSize: font, marginLeft: px(28) }}>
          TOP OF THE LIST WINS
        </text>
      )}
    </box>
  );
}
