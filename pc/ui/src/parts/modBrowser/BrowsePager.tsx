import { EFormFactor } from "@/types/engine";
import type { TBox } from "@/types/layout";
import { EPagerItem } from "@/types/modBrowser";
import type { TCatalogListing } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import { FrameButton } from "@/components/buttons/FrameButton";
import "./browsePager.css";

export interface IBrowsePagerProps {
  box: TBox;
  font: number;
  buttonWidth: number;
  gap: number;
  listing: TCatalogListing | undefined;
  focus: number | null;
  onHover: (item: EPagerItem) => void;
  onTurn: (delta: number) => void;
}

export function BrowsePager({ box, font, buttonWidth, gap, listing, focus, onHover, onTurn }: IBrowsePagerProps) {
  const { formFactor } = useUiScale();
  const compact = formFactor === EFormFactor.Phone;
  const page = listing?.page ?? 1;
  const totalPages = Math.max(1, listing?.totalPages ?? 1);

  return (
    <box className="browsePager" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <FrameButton
        width={buttonWidth}
        height={box.height}
        font={font}
        label={compact ? "Prev" : "Previous"}
        disabled={page <= 1}
        selected={focus === EPagerItem.Previous}
        onHover={() => onHover(EPagerItem.Previous)}
        onPress={() => onTurn(-1)}
      />
      <text className="browsePagerText" style={{ fontSize: font, marginLeft: gap, marginRight: gap }}>
        {compact ? `${page} / ${totalPages}` : `Page ${page} of ${totalPages}`}
      </text>
      <FrameButton
        width={buttonWidth}
        height={box.height}
        font={font}
        label="Next"
        disabled={page >= totalPages}
        selected={focus === EPagerItem.Next}
        onHover={() => onHover(EPagerItem.Next)}
        onPress={() => onTurn(1)}
      />
    </box>
  );
}
