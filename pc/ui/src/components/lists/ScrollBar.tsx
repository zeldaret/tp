import { EArrowDirection } from "@/types/buttons";
import { ArrowButton } from "@/components/buttons/ArrowButton/ArrowButton";
import "./list.css";

export interface IScrollBarProps {
  width: number;
  height: number;
  offset: number;
  maxOffset: number;
  onScroll: (offset: number) => void;
}

export function ScrollBar({ width, height, offset, maxOffset, onScroll }: IScrollBarProps) {
  const trackHeight = height - width * 2 - 8;
  const trackWidth = Math.max(2, Math.round(width * 0.3));
  const viewport = height;
  const thumbHeight = Math.max(Math.round(width * 1.5), Math.round((viewport / (viewport + maxOffset)) * trackHeight));
  const thumbTop = maxOffset > 0 ? Math.round((offset / maxOffset) * (trackHeight - thumbHeight)) : 0;
  const page = Math.round(viewport * 0.8);

  return (
    <box className="scrollBar" style={{ width, height }}>
      <ArrowButton direction={EArrowDirection.Up} size={width} dim={offset <= 0} onPress={() => onScroll(Math.max(0, offset - page))} />
      <box className="scrollTrack" style={{ width: trackWidth, height: trackHeight, marginTop: 4, marginBottom: 4, borderRadius: trackWidth }}>
        <box className="scrollThumb" style={{ top: thumbTop, width: trackWidth, height: thumbHeight, borderRadius: trackWidth }} />
      </box>
      <ArrowButton
        direction={EArrowDirection.Down}
        size={width}
        dim={offset >= maxOffset}
        onPress={() => onScroll(Math.min(maxOffset, offset + page))}
      />
    </box>
  );
}
