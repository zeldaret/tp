import type { TBox } from "@/types/layout";
import type { TTheme } from "@/types/themes";
import { useUiScale } from "@/hooks";
import "./themePreview.css";

export interface IThemePreviewProps {
  box: TBox;
  theme: TTheme;
}

export function ThemePreview({ box, theme }: IThemePreviewProps) {
  const { px } = useUiScale();
  const sourceWidth = theme.previewWidth && theme.previewWidth > 0 ? theme.previewWidth : 1;
  const sourceHeight = theme.previewHeight && theme.previewHeight > 0 ? theme.previewHeight : 1;
  const pad = px(24);
  const maxWidth = Math.max(1, box.width - pad);
  const maxHeight = Math.max(1, box.height - pad);
  const fitsWidth = maxWidth * (sourceHeight / sourceWidth) <= maxHeight;
  const imageWidth = fitsWidth ? maxWidth : maxHeight * (sourceWidth / sourceHeight);
  const imageHeight = fitsWidth ? maxWidth * (sourceHeight / sourceWidth) : maxHeight;

  return (
    <box className="themePreview" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <image key={theme.id} className="themePreviewImage" src={theme.previewUrl} style={{ width: imageWidth, height: imageHeight }} />
    </box>
  );
}
