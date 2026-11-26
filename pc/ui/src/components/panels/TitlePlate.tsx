import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import "./titlePlate.css";

export interface ITitlePlateProps {
  box: TBox;
  title: string;
  crest?: boolean;
  entering?: boolean;
}

export function TitlePlate({ box, title, crest = false, entering = false }: ITitlePlateProps) {
  const { px } = useUiScale();
  const crestSize = px(42);

  return (
    <box
      className={entering ? "titlePlate titlePlateIn" : "titlePlate"}
      style={{
        left: box.left,
        top: box.top,
        width: box.width,
        height: box.height,
        borderRadius: px(12),
        borderWidth: Math.max(1, px(2)),
      }}
    >
      <box className="titlePlateSheen" style={{ height: Math.round(box.height * 0.45), borderRadius: px(10) }} />
      {crest && (
        <image
          className="titlePlateCrest"
          src="images/wolf.png"
          style={{ width: crestSize, height: crestSize, marginRight: px(12) }}
        />
      )}
      <text className="titlePlateText" style={{ fontSize: px(28) }}>
        {title}
      </text>
    </box>
  );
}
