import { useEffect, useState } from "react";
import { getMaxScroll, getScrollY, scrollTo } from "creact";
import type { CrNodeHandle } from "creact";
import { EArrowDirection } from "@/types/buttons";
import { ArrowButton } from "@/components/buttons/ArrowButton/ArrowButton";
import "./list.css";

export interface IScrollBarProps {
  view: CrNodeHandle | null;
  width: number;
  height: number;
}

export function ScrollBar({ view, width, height }: IScrollBarProps) {
  const [{ scrollTop, maxScroll }, setScroll] = useState({ scrollTop: 0, maxScroll: 0 });

  useEffect(() => {
    let frame = 0;
    let shown = { scrollTop: -1, maxScroll: -1 };

    const track = (): void => {
      const next = { scrollTop: Math.round(getScrollY(view)), maxScroll: Math.round(getMaxScroll(view)) };
      if (next.scrollTop !== shown.scrollTop || next.maxScroll !== shown.maxScroll) {
        shown = next;
        setScroll(next);
      }
      frame = requestAnimationFrame(track);
    };

    frame = requestAnimationFrame(track);

    return () => cancelAnimationFrame(frame);
  }, [view]);

  if (maxScroll <= 0) return null;

  const trackHeight = height - width * 2 - 8;
  const trackWidth = Math.max(2, Math.round(width * 0.3));
  const thumbHeight = Math.max(Math.round(width * 1.5), Math.round((height / (height + maxScroll)) * trackHeight));
  const thumbTop = Math.round((scrollTop / maxScroll) * (trackHeight - thumbHeight));
  const page = Math.round(height * 0.8);

  return (
    <box className="scrollBar" style={{ width, height }}>
      <ArrowButton direction={EArrowDirection.Up} size={width} dim={scrollTop <= 0} onPress={() => scrollTo(view, Math.max(0, scrollTop - page))} />
      <box className="scrollTrack" style={{ width: trackWidth, height: trackHeight, marginTop: 4, marginBottom: 4, borderRadius: trackWidth }}>
        <box className="scrollThumb" style={{ top: thumbTop, width: trackWidth, height: thumbHeight, borderRadius: trackWidth }} />
      </box>
      <ArrowButton
        direction={EArrowDirection.Down}
        size={width}
        dim={scrollTop >= maxScroll}
        onPress={() => scrollTo(view, Math.min(maxScroll, scrollTop + page))}
      />
    </box>
  );
}
