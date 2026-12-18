import type { TModImage } from "@/types/modBrowser";
import { containSize } from "@/utils/modBrowser/containSize";
import { coverUv } from "@/utils/modBrowser/coverUv";
import { modImagePath, roundedModImagePath } from "@/utils/modBrowser/modImagePath";
import "./modImage.css";

const fallbackRatio = 16 / 9;
const fillTolerance = 0.04;

export interface IModImageProps {
  image: TModImage | undefined;
  sourceWidth: number;
  width: number;
  height: number;
  rounded?: boolean;
  radius?: number;
  roundBottom?: boolean;
}

export function ModImage({ image, sourceWidth, width, height, rounded = false, radius = 0, roundBottom = false }: IModImageProps) {
  const bottomRadius = roundBottom ? radius : 0;
  const corners = rounded
    ? { borderTopLeftRadius: radius, borderTopRightRadius: radius, borderBottomLeftRadius: bottomRadius, borderBottomRightRadius: bottomRadius }
    : {};
  if (!image?.url) {
    return (
      <box className="modImage" style={{ width, height, ...corners }}>
        <image className="modImageEmpty" src="images/wolf.png" style={{ width: Math.round(height * 0.5), height: Math.round(height * 0.5) }} />
      </box>
    );
  }

  const imageRatio = image.width > 0 && image.height > 0 ? image.width / image.height : fallbackRatio;
  const boxRatio = width / height;
  const fillsBox = rounded && Math.abs(imageRatio / boxRatio - 1) < fillTolerance;
  const fitted = fillsBox ? { width, height } : containSize(imageRatio, width, height);
  const source = rounded ? roundedModImagePath(image.url, sourceWidth, Math.round((radius / width) * 1000), roundBottom) : modImagePath(image.url, sourceWidth);

  return (
    <box className="modImage" style={{ width, height, ...corners }}>
      {!rounded && <image key={`${image.url}:backdrop`} className="modImageBackdrop" src={source} style={{ width, height, uv: coverUv(imageRatio, width / height) }} />}
      {!rounded && <box className="modImageShade" style={{ width, height }} />}
      <image
        key={image.url}
        className="modImagePicture"
        src={source}
        style={{ width: fitted.width, height: fitted.height, left: Math.round((width - fitted.width) / 2), top: Math.round((height - fitted.height) / 2) }}
      />
    </box>
  );
}
