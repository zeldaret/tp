import type { ReactNode } from "react";
import type { TBox } from "@/types/layout";
import { useUiScale } from "@/hooks";
import "./emptyState.css";

export interface IEmptyStateProps {
  box: TBox;
  title: string;
  body: string;
  children?: ReactNode;
}

export function EmptyState({ box, title, body, children }: IEmptyStateProps) {
  const { px } = useUiScale();
  const crestSize = Math.round(Math.min(px(150), box.height * 0.32));
  const bodyFont = px(21);

  return (
    <box className="emptyState" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <image className="emptyStateCrest" src="images/wolf.png" style={{ width: crestSize, height: crestSize, marginBottom: px(18) }} />
      <text className="emptyStateTitle" style={{ fontSize: px(30) }}>
        {title}
      </text>
      <box className="emptyStateRule" style={{ width: Math.round(Math.min(box.width * 0.5, px(360))), marginTop: px(12), marginBottom: px(14) }} />
      <text
        className="emptyStateBody"
        style={{ fontSize: bodyFont, width: Math.round(Math.min(box.width * 0.8, px(760))), lineHeight: `${Math.round(bodyFont * 1.45)}px` }}
      >
        {body}
      </text>
      {children}
    </box>
  );
}
