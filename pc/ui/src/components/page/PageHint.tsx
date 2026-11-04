import { useGameVersion, useUiScale } from "@/hooks";
import "./pageHint.css";

export interface IPageHintProps {
  text: string;
  delay?: number;
}

export function PageHint({ text, delay = 0 }: IPageHintProps) {
  const { px } = useUiScale();
  const version = useGameVersion();
  const gutter = px(96);
  const diamond = px(8);

  return (
    <box className="pageHint" style={{ height: px(92), animationDelay: `${delay}ms` }}>
      <box className="pageHintLeft" style={{ paddingLeft: gutter }}>
        <box className="pageHintDiamond" style={{ width: diamond, height: diamond, marginRight: px(14) }} />
        <text key={text} className="pageHintText" style={{ fontSize: px(19) }}>
          {text}
        </text>
      </box>
      <text className="pageHintVersion" style={{ fontSize: px(17), marginRight: gutter }}>
        {version}
      </text>
    </box>
  );
}
