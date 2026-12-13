import type { ReactNode } from "react";
import { useGameVersion, useUiScale } from "@/hooks";
import { pageFrameLayout } from "./pageFrameLayout";
import "./pageHint.css";

export interface IPageHintProps {
  text: string;
  delay?: number;
  aside?: ReactNode;
}

export function PageHint({ text, delay = 0, aside }: IPageHintProps) {
  const ui = useUiScale();
  const { px } = ui;
  const frame = pageFrameLayout(ui);
  const version = useGameVersion();
  const diamond = px(8);

  return (
    <box
      className="pageHint"
      style={{ height: frame.footerHeight, paddingBottom: frame.footerPadBottom, animationDelay: `${delay}ms` }}
    >
      <box className="pageHintLeft" style={{ paddingLeft: frame.gutterLeft }}>
        <box className="pageHintDiamond" style={{ width: diamond, height: diamond, marginRight: px(14) }} />
        <text key={text} className="pageHintText" style={{ fontSize: frame.hintFont }}>
          {text}
        </text>
      </box>
      <box className="pageHintRight" style={{ paddingRight: frame.gutterRight }}>
        {aside}
        <text className="pageHintVersion" style={{ fontSize: frame.versionFont }}>
          {version}
        </text>
      </box>
    </box>
  );
}
