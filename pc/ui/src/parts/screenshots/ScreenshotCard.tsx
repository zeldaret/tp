import type { TBox } from "@/types/layout";
import type { TScreenshot } from "@/types/screenshots";
import { GoldSlab } from "@/components/buttons/GoldSlab";
import { screenshotDate } from "@/utils/screenshots/screenshotDate";
import { thumbnailSource } from "@/utils/screenshots/thumbnailSource";
import "./screenshotCard.css";

export interface IScreenshotCardProps {
  screenshot: TScreenshot;
  box: TBox;
  inset: number;
  captionHeight: number;
  font: number;
  selected: boolean;
  delay: number;
  onHover: () => void;
  onPress: () => void;
}

export function ScreenshotCard({ screenshot, box, inset, captionHeight, font, selected, delay, onHover, onPress }: IScreenshotCardProps) {
  const imageWidth = box.width - inset * 2;
  const imageHeight = box.height - captionHeight - inset * 2;

  return (
    <box className="screenshotCard" style={{ left: box.left, top: box.top }}>
      <GoldSlab width={box.width} height={box.height} selected={selected} pressed={false} delay={delay} slate onHover={onHover} onPress={onPress}>
        <box className="screenshotCardBody" style={{ width: box.width, height: box.height, paddingTop: inset }}>
          <image className="screenshotCardImage" src={thumbnailSource(screenshot.file)} style={{ width: imageWidth, height: imageHeight }} />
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
