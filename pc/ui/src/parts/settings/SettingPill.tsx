import type { ReactNode } from "react";
import { useUiScale } from "@/hooks";
import { strokeWidth } from "@/engine/boxes";
import "./settingPill.css";

export interface ISettingPillProps {
  width: number;
  height: number;
  lit: boolean;
  onPress: () => void;
  children: ReactNode;
}

export function SettingPill({ width, height, lit, onPress, children }: ISettingPillProps) {
  const { scale, px } = useUiScale();

  return (
    <box
      className={lit ? "settingPill settingPillLit" : "settingPill"}
      style={{ width, height, borderWidth: lit ? strokeWidth(scale) : 1, borderRadius: Math.max(2, px(5)) }}
      onClick={onPress}
    >
      <box className="settingPillSheen" style={{ height: Math.round(height * 0.48), borderRadius: Math.max(1, px(4)) }} />
      {children}
    </box>
  );
}
