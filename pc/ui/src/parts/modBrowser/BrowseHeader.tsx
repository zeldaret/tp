import type { TModBrowserLayout } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import "./browseHeader.css";

export interface IBrowseHeaderProps {
  layout: TModBrowserLayout;
  total: number;
}

export function BrowseHeader({ layout, total }: IBrowseHeaderProps) {
  const { px } = useUiScale();
  const { header } = layout;

  return (
    <box className="browseHeader" style={{ left: header.left, top: header.top, width: header.width, height: header.height }}>
      <text className="browseHeaderTitle" style={{ fontSize: px(30), letterSpacing: px(4) }}>
        MODS
      </text>
      <text className="browseHeaderCount" style={{ fontSize: layout.smallFont, marginLeft: px(20) }}>
        {`${total.toLocaleString("en-US")} ${total === 1 ? "mod" : "mods"} for Courage Reborn`}
      </text>
    </box>
  );
}
