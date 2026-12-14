import { EArrowDirection } from "@/types/buttons";
import type { TScreenshot, TScreenshotsPanel } from "@/types/screenshots";
import { ArrowButton } from "@/components/buttons/ArrowButton/ArrowButton";
import { FrameButton } from "@/components/buttons/FrameButton";
import { formatFileSize } from "@/utils/format/formatFileSize";
import { screenshotDate } from "@/utils/screenshots/screenshotDate";
import "./viewerControls.css";

export interface IViewerControlsProps {
  panel: TScreenshotsPanel;
  buttonFont: number;
  screenshot: TScreenshot;
  position: number;
  total: number;
  onStep: (delta: number) => void;
  onToggleInMenu: () => void;
  onDelete: () => void;
}

export function ViewerControls({ panel, buttonFont, screenshot, position, total, onStep, onToggleInMenu, onDelete }: IViewerControlsProps) {
  const { box, buttonHeight, gap, arrowSize } = panel;
  const stepWidth = Math.round((box.width - gap) / 2);

  const step = (direction: EArrowDirection, delta: number, enabled: boolean) => (
    <box className="viewerControlsStep" style={{ width: stepWidth, height: buttonHeight }} onClick={() => onStep(delta)}>
      <ArrowButton direction={direction} size={arrowSize} dim={!enabled} onPress={() => onStep(delta)} />
    </box>
  );

  return (
    <box className="viewerControls" style={{ left: box.left, top: box.top, width: box.width, height: box.height, gap }}>
      <box className="viewerControlsInfo">
        <text className="viewerControlsTitle" style={{ fontSize: panel.titleFont }}>
          {`${position} / ${total}`}
        </text>
        <text className="viewerControlsText" style={{ fontSize: panel.bodyFont }}>
          {screenshotDate(screenshot)}
        </text>
        <text className="viewerControlsText viewerControlsMuted" style={{ fontSize: panel.bodyFont }}>
          {formatFileSize(screenshot.size)}
        </text>
      </box>
      <box className="viewerControlsSteps">
        {step(EArrowDirection.Left, -1, position > 1)}
        {step(EArrowDirection.Right, 1, position < total)}
      </box>
      <FrameButton
        width={box.width}
        height={buttonHeight}
        font={buttonFont}
        label={screenshot.inMenu ? "Hide from Menu" : "Show in Menu"}
        selected={false}
        onPress={onToggleInMenu}
      />
      <FrameButton width={box.width} height={buttonHeight} font={buttonFont} label="Delete" selected={false} danger onPress={onDelete} />
    </box>
  );
}
