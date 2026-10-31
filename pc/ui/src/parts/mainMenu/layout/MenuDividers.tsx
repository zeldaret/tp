import { useUiScale } from "@/hooks";
import "./menuDividers.css";

export function MenuDividers() {
  const { px } = useUiScale();
  const thick = Math.max(1, px(2));
  const faint = px(6);

  return (
    <box className="menuDividers">
      <box className="menuDivider menuDividerTop" style={{ height: px(112) }}>
        <box className="menuDividerFill menuDividerFillTop" />
        <box className="menuDividerRule" style={{ bottom: 0, height: thick }} />
        <box className="menuDividerFaint" style={{ bottom: -faint, height: 1 }} />
      </box>
      <box className="menuDivider menuDividerBottom" style={{ height: px(92) }}>
        <box className="menuDividerFill menuDividerFillBottom" />
        <box className="menuDividerRule" style={{ top: 0, height: thick }} />
        <box className="menuDividerFaint" style={{ top: -faint, height: 1 }} />
      </box>
    </box>
  );
}
