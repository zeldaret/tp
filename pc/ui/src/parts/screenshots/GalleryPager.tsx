import { EArrowDirection } from "@/types/buttons";
import type { TBox } from "@/types/layout";
import type { TScreenshotsPager } from "@/types/screenshots";
import { ArrowButton } from "@/components/buttons/ArrowButton/ArrowButton";
import "./galleryPager.css";

export interface IGalleryPagerProps {
  pager: TScreenshotsPager;
  page: number;
  pages: number;
  onTurn: (delta: number) => void;
}

export function GalleryPager({ pager, page, pages, onTurn }: IGalleryPagerProps) {
  if (pages < 2) return null;

  const zone = (box: TBox, direction: EArrowDirection, delta: number, enabled: boolean) => (
    <box className="galleryPagerZone" style={{ left: box.left, top: box.top, width: box.width, height: box.height }} onClick={() => onTurn(delta)}>
      <ArrowButton direction={direction} size={pager.arrowSize} dim={!enabled} onPress={() => onTurn(delta)} />
    </box>
  );

  return (
    <>
      {zone(pager.previous, EArrowDirection.Left, -1, page > 0)}
      {zone(pager.next, EArrowDirection.Right, 1, page < pages - 1)}
    </>
  );
}
