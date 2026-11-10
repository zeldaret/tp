import type { ReactNode } from "react";
import { MenuDividers } from "@/layouts/menu/MenuDividers";
import "./overlayLayout.css";

export interface IOverlayLayoutProps {
  clear?: boolean;
  children: ReactNode;
}

export function OverlayLayout({ clear = false, children }: IOverlayLayoutProps) {
  return (
    <box className="overlayLayout">
      {!clear && <box className="overlayLayoutFill overlayLayoutShade" />}
      {!clear && <box className="overlayLayoutFill overlayLayoutVignette" />}
      <MenuDividers intro={false} />
      {children}
    </box>
  );
}
