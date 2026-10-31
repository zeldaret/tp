import { useGameVersion, useUiScale } from "@/hooks";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import "./menuHint.css";

export function MenuHint() {
  const { entry } = useMenu();
  const { px } = useUiScale();
  const version = useGameVersion();
  const text = entry?.hint ?? "";

  const gutter = px(96);
  const diamond = px(8);

  return (
    <box className="menuHint" style={{ height: px(92) }}>
      <box className="menuHintLeft" style={{ paddingLeft: gutter }}>
        <box className="menuHintDiamond" style={{ width: diamond, height: diamond, marginRight: px(14) }} />
        <text key={text} className="menuHintText" style={{ fontSize: px(19) }}>
          {text}
        </text>
      </box>
      <text className="menuHintVersion" style={{ fontSize: px(17), marginRight: gutter }}>
        {version}
      </text>
    </box>
  );
}
