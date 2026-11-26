import { useUiScale } from "@/hooks";
import "./settingHeader.css";

export interface ISettingHeaderProps {
  width: number;
  height: number;
  font: number;
  label: string;
}

export function SettingHeader({ width, height, font, label }: ISettingHeaderProps) {
  const { px } = useUiScale();

  return (
    <box className="settingHeader" style={{ width, height, paddingLeft: px(10) }}>
      <text className="settingHeaderLabel" style={{ fontSize: font, letterSpacing: px(2) }}>
        {label.toUpperCase()}
      </text>
    </box>
  );
}
