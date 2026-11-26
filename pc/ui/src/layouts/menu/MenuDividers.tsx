import { useUiScale } from "@/hooks";
import "./menuDividers.css";

export interface IMenuDividersProps {
  intro: boolean;
}

export function MenuDividers({ intro }: IMenuDividersProps) {
  const { px } = useUiScale();
  const thick = Math.max(1, px(2));
  const faint = px(6);
  const animated = (className: string, introClassName: string): string => (intro ? `${className} ${introClassName}` : className);

  return (
    <box className="menuDividers">
      <box className={animated("menuDivider menuDividerTop", "menuDividerTopIn")} style={{ height: px(112) }}>
        <box className="menuDividerFill menuDividerFillTop" />
        <box className={animated("menuDividerRule", "menuDividerDrawIn")} style={{ bottom: 0, height: thick }} />
        <box className={animated("menuDividerFaint", "menuDividerDrawIn")} style={{ bottom: -faint, height: 1 }} />
      </box>
      <box className={animated("menuDivider menuDividerBottom", "menuDividerBottomIn")} style={{ height: px(92) }}>
        <box className="menuDividerFill menuDividerFillBottom" />
        <box className={animated("menuDividerRule", "menuDividerDrawIn")} style={{ top: 0, height: thick }} />
        <box className={animated("menuDividerFaint", "menuDividerDrawIn")} style={{ top: -faint, height: 1 }} />
      </box>
    </box>
  );
}
