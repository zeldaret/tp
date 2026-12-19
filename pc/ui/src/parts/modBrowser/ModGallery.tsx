import type { TModImage } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import { ModImage } from "./ModImage";
import "./modGallery.css";

const mainSourceWidth = 1080;
const thumbSourceWidth = 384;

export interface IModGalleryProps {
  images: readonly TModImage[];
  selected: number;
  width: number;
  onSelect: (index: number) => void;
}

export function ModGallery({ images, selected, width, onSelect }: IModGalleryProps) {
  const { px } = useUiScale();
  const mainHeight = Math.round((width * 9) / 16);
  const thumbWidth = px(128);
  const thumbHeight = Math.round((thumbWidth * 9) / 16);

  return (
    <box className="modGallery">
      <box className="modGalleryMain" style={{ borderRadius: px(12) }}>
        <ModImage image={images[selected]} sourceWidth={mainSourceWidth} width={width} height={mainHeight} rounded roundBottom radius={px(11)} />
      </box>
      {images.length > 1 && (
        <box className="modGalleryThumbs" style={{ marginTop: px(10), gap: px(10) }}>
          {images.map((image, index) => (
            <box
              key={image.url}
              className={index === selected ? "modGalleryThumb modGalleryThumbOn" : "modGalleryThumb"}
              style={{ borderRadius: px(8) }}
              onClick={() => onSelect(index)}
            >
              <ModImage image={image} sourceWidth={thumbSourceWidth} width={thumbWidth} height={thumbHeight} rounded roundBottom radius={px(6)} />
            </box>
          ))}
        </box>
      )}
    </box>
  );
}
