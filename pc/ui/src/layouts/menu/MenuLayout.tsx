import type { ReactNode } from "react";
import { useUiScale } from "@/hooks";
import { Backdrop } from "@/components/backgrounds/Backdrop";
import { MenuDividers } from "./MenuDividers";
import "./menuLayout.css";

export interface IMenuLayoutProps {
  intro: boolean;
  screenshots?: boolean;
  children: ReactNode;
}

export function MenuLayout({ intro, screenshots = false, children }: IMenuLayoutProps) {
  const { screen } = useUiScale();

  return (
    <box className="menuLayout">
      <Backdrop screen={screen} screenshots={screenshots} />
      <MenuDividers intro={intro} />
      {children}
    </box>
  );
}
