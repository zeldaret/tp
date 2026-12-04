import type { TScreenshot, TScreenshotsLayout } from "@/types/screenshots";
import { ScreenshotCard } from "./ScreenshotCard";

const staggerMS = 40;

export interface IScreenshotGridProps {
  layout: TScreenshotsLayout;
  screenshots: readonly TScreenshot[];
  firstIndex: number;
  focus: number | null;
  onHover: (index: number) => void;
  onPress: (index: number) => void;
}

export function ScreenshotGrid({ layout, screenshots, firstIndex, focus, onHover, onPress }: IScreenshotGridProps) {
  return (
    <>
      {layout.cells.map((box, cell) => {
        const index = firstIndex + cell;
        const screenshot = screenshots[index];
        if (!screenshot) return null;

        return (
          <ScreenshotCard
            key={screenshot.file}
            screenshot={screenshot}
            box={box}
            inset={layout.frameInset}
            captionHeight={layout.captionHeight}
            font={layout.captionFont}
            markerSize={layout.markerSize}
            selected={focus === index}
            delay={cell * staggerMS}
            onHover={() => onHover(index)}
            onPress={() => onPress(index)}
          />
        );
      })}
    </>
  );
}
