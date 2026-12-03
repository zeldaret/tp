import type { TBox } from "@/types/layout";
import type { TScreenshot } from "@/types/screenshots";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { PictureIcon } from "@/components/icons/PictureIcon";
import { screenshotDate } from "@/utils/screenshots/screenshotDate";
import { thumbnailSource } from "@/utils/screenshots/thumbnailSource";
import "./screenshotCard.css";

export interface IScreenshotCardProps {
  screenshot: TScreenshot;
  box: TBox;
  inset: number;
  captionHeight: number;
  font: number;
  markerSize: number;
  selected: boolean;
  delay: number;
  onHover: () => void;
  onPress: () => void;
}

export function ScreenshotCard({ screenshot, box, inset, captionHeight, font, markerSize, selected, delay, onHover, onPress }: IScreenshotCardProps) {
  const imageWidth = box.width - inset * 2;
  const imageHeight = box.height - captionHeight - inset * 2;

  return (
    <box className="screenshotCard" style={{ left: box.left, top: box.top }}>
      <GoldSlab width={box.width} height={box.height} selected={selected} pressed={false} delay={delay} slate onHover={onHover} onPress={onPress}>
        <box className="screenshotCardBody" style={{ width: box.width, height: box.height, paddingTop: inset }}>
          <box className="screenshotCardFrame" style={{ width: imageWidth, height: imageHeight }}>
            <image className="screenshotCardImage" src={thumbnailSource(screenshot.file)} style={{ width: imageWidth, height: imageHeight }} />
            {!screenshot.inMenu && (
              <box className="screenshotCardMarker" style={{ top: inset, right: inset, width: markerSize, height: markerSize, borderRadius: markerSize }}>
                <PictureIcon size={Math.round(markerSize * 0.62)} color="rgba(239, 230, 204, 0.85)" off />
              </box>
            )}
          </box>
          <text
            className={selected ? "screenshotCardCaption screenshotCardCaptionOn" : "screenshotCardCaption"}
            style={{ fontSize: font, lineHeight: `${captionHeight + inset}px` }}
          >
            {screenshotDate(screenshot)}
          </text>
        </box>
      </GoldSlab>
    </box>
  );
}
