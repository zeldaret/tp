import { useState } from "react";
import type { TViewport } from "@/types/engine";
import { useScreenshots, useSlideIndex } from "@/hooks";
import { screenshotSource } from "@/utils/screenshots/screenshotSource";
import "./screenshotBackdrop.css";

const slideMS = 12000;

export interface IScreenshotBackdropProps {
  screen: TViewport;
}

export function ScreenshotBackdrop({ screen }: IScreenshotBackdropProps) {
  const files = useScreenshots();
  const slide = useSlideIndex(slideMS);
  const [firstSlide] = useState(slide);

  const shown = (files ?? []).filter((screenshot) => screenshot.inMenu);
  const current = shown.length > 0 ? shown[slide % shown.length] : undefined;
  const previous = slide > firstSlide && shown.length > 1 ? shown[(slide - 1) % shown.length] : undefined;
  if (!current) return null;

  const imageSize = { width: screen.width, height: screen.height };

  return (
    <box className="screenshotBackdrop">
      {previous && (
        <box key={`${slide - 1}-${previous.file}`} className="screenshotBackdropSlide">
          <image className="screenshotBackdropImage" src={screenshotSource(previous.file)} style={imageSize} />
        </box>
      )}
      <box key={`${slide}-${current.file}`} className="screenshotBackdropSlide">
        <image className="screenshotBackdropImage" src={screenshotSource(current.file)} style={imageSize} />
      </box>
      <box className="screenshotBackdropShade" />
    </box>
  );
}
