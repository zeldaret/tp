import type { EChoiceIcon } from "@/types/firstRun";
import { useUiScale } from "@/hooks";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { ChoiceIcon } from "./ChoiceIcon";
import "./choiceCard.css";

export interface IChoiceCardProps {
  width: number;
  height: number;
  icon: EChoiceIcon;
  title: string;
  description: string;
  focused: boolean;
  chosen: boolean;
  onHover: () => void;
  onPress: () => void;
}

export function ChoiceCard({ width, height, icon, title, description, focused, chosen, onHover, onPress }: IChoiceCardProps) {
  const { px } = useUiScale();
  const padding = px(26);
  const descriptionFont = px(20);
  const lampSize = px(10);
  const lit = focused || chosen;

  return (
    <box className="choiceCard">
      <GoldSlab width={width} height={height} selected={focused} pressed={false} delay={0} onHover={onHover} onPress={onPress}>
        <box className="choiceCardBody" style={{ width, height, paddingLeft: padding, paddingRight: padding, paddingTop: padding, paddingBottom: padding }}>
          <ChoiceIcon icon={icon} size={px(104)} lit={lit} />
          <text className={lit ? "choiceCardTitle choiceCardTitleLit" : "choiceCardTitle"} style={{ fontSize: px(30), marginTop: px(12) }}>
            {title}
          </text>
          <box className="choiceCardRule" style={{ width: Math.round(width * 0.5), marginTop: px(10), marginBottom: px(12) }} />
          <text
            className="choiceCardDescription"
            style={{ fontSize: descriptionFont, width: width - padding * 2, lineHeight: `${Math.round(descriptionFont * 1.35)}px` }}
          >
            {description}
          </text>
          <box className={chosen ? "choiceCardBadge choiceCardBadgeOn" : "choiceCardBadge"} style={{ height: Math.round(descriptionFont * 1.4), marginTop: px(10) }}>
            <box className="choiceCardLamp" style={{ width: lampSize, height: lampSize, borderRadius: lampSize, marginRight: px(8) }} />
            <text className="choiceCardBadgeText" style={{ fontSize: px(16), letterSpacing: px(3) }}>
              CHOSEN
            </text>
          </box>
        </box>
      </GoldSlab>
    </box>
  );
}
