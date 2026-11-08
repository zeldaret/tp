import type { ReactNode } from "react";
import { MenuDividers } from "@/layouts/menu/MenuDividers";
import "./overlayLayout.css";

export interface IOverlayLayoutProps {
  children: ReactNode;
}

export function OverlayLayout({ children }: IOverlayLayoutProps) {
  return (
    <box className="overlayLayout">
      <box className="overlayLayoutFill overlayLayoutShade" />
      <box className="overlayLayoutFill overlayLayoutVignette" />
      <MenuDividers intro={false} />
      {children}
    </box>
  );
}
