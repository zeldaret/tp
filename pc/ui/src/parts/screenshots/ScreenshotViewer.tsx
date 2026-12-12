import type { TScreenshot, TScreenshotsLayout } from "@/types/screenshots";
import { useUiScale } from "@/hooks";
import { strokeWidth } from "@/engine/boxes";
import { PictureIcon } from "@/components/icons/PictureIcon";
import { screenshotCaption } from "@/utils/screenshots/screenshotCaption";
import { screenshotSource } from "@/utils/screenshots/screenshotSource";
import { ViewerControls } from "./ViewerControls";
import "./screenshotViewer.css";

export interface IScreenshotViewerProps {
  layout: TScreenshotsLayout;
  screenshot: TScreenshot;
  position: number;
  total: number;
  onClose: () => void;
  onToggleInMenu: () => void;
  onStep: (delta: number) => void;
  onDelete: () => void;
}

export function ScreenshotViewer({ layout, screenshot, position, total, onClose, onToggleInMenu, onStep, onDelete }: IScreenshotViewerProps) {
  const { scale } = useUiScale();
  const { viewer, viewerCaption, captionFont, markerSize } = layout;
  const toggleColor = screenshot.inMenu ? "#efe6cc" : "rgba(239, 230, 204, 0.55)";

  return (
    <>
      <box
        className="screenshotViewer"
        style={{ left: viewer.left, top: viewer.top, width: viewer.width, height: viewer.height, borderWidth: strokeWidth(scale, 1.5) }}
        onClick={onClose}
      >
        <image key={screenshot.file} className="screenshotViewerImage" src={screenshotSource(screenshot.file)} style={{ width: viewer.width, height: viewer.height }} />
      </box>
      {layout.panel ? (
        <ViewerControls
          panel={layout.panel}
          buttonFont={layout.buttonFont}
          screenshot={screenshot}
          position={position}
          total={total}
          onStep={onStep}
          onToggleInMenu={onToggleInMenu}
          onDelete={onDelete}
        />
      ) : (
        <box className="screenshotViewerCaption" style={{ left: viewerCaption.left, top: viewerCaption.top, width: viewerCaption.width, height: viewerCaption.height }}>
          <text className="screenshotViewerText" style={{ fontSize: captionFont }}>
            {screenshotCaption(screenshot, position, total)}
          </text>
          <box
            className="screenshotViewerToggle"
            style={{ right: viewerCaption.width - viewer.left - viewer.width + viewerCaption.left, height: viewerCaption.height }}
            onClick={(event) => {
              event.stopPropagation();
              onToggleInMenu();
            }}
          >
            <PictureIcon size={markerSize} color={toggleColor} off={!screenshot.inMenu} />
            <text className="screenshotViewerText" style={{ fontSize: captionFont, color: toggleColor, marginLeft: Math.round(markerSize * 0.3) }}>
              {screenshot.inMenu ? "In Menu Background" : "Not in Menu Background"}
            </text>
          </box>
        </box>
      )}
    </>
  );
}
