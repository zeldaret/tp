import { EChoiceIcon } from "@/types/firstRun";
import "./choiceIcon.css";

export interface IChoiceIconProps {
  icon: EChoiceIcon;
  size: number;
  lit: boolean;
}

export function ChoiceIcon({ icon, size, lit }: IChoiceIconProps) {
  const iconColor = lit ? "#f0cf6a" : "#bfa25a";
  const className = lit ? "choiceIcon choiceIconLit" : "choiceIcon";

  if (icon === EChoiceIcon.Wolf) return <image className={className} src="images/wolf.png" style={{ width: size, height: size }} />;

  return (
    <svg className={className} viewBox="0 0 64 64" style={{ width: size, height: size }}>
      {icon === EChoiceIcon.Triforce && <path d="M 32 6 L 45 29 L 19 29 Z M 19 31 L 32 54 L 6 54 Z M 45 31 L 58 54 L 32 54 Z" fill={iconColor} />}
      {icon === EChoiceIcon.Chest && (
        <g fill="none" stroke={iconColor} strokeWidth={3} strokeLinejoin="round">
          <path d="M 10 30 L 54 30 L 54 54 L 10 54 Z" />
          <path d="M 10 30 C 10 14 54 14 54 30" />
          <path d="M 28 30 L 36 30 L 36 40 L 28 40 Z" fill={iconColor} />
          <path d="M 22 19 L 22 30 M 42 19 L 42 30" />
        </g>
      )}
      {icon === EChoiceIcon.Hourglass && (
        <g fill="none" stroke={iconColor} strokeWidth={3} strokeLinejoin="round" strokeLinecap="round">
          <path d="M 16 8 L 48 8 M 16 56 L 48 56" />
          <path d="M 20 8 C 20 24 44 26 44 32 C 44 38 20 40 20 56 M 44 8 C 44 24 20 26 20 32 C 20 38 44 40 44 56" />
          <path d="M 26 50 L 38 50 L 32 42 Z" fill={iconColor} />
        </g>
      )}
    </svg>
  );
}
