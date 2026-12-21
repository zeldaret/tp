import { useEffect, useRef, useState } from "react";
import { getMaxScroll, getScrollY, scrollTo } from "@getcreact/creact";
import type { CrElement, CrPointerEvent } from "@getcreact/creact";
import { EArrowDirection } from "@/types/buttons";
import { ArrowButton } from "@/components/buttons/ArrowButton/ArrowButton";
import { clamp } from "@/utils/math/clamp";
import "./list.css";

export interface IScrollBarProps {
  view: CrElement | null;
  width: number;
  height: number;
}

export function ScrollBar({ view, width, height }: IScrollBarProps) {
  const [{ scrollTop, maxScroll }, setScroll] = useState({ scrollTop: 0, maxScroll: 0 });
  const grabOffset = useRef<number | null>(null);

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
  const thumbTravel = trackHeight - thumbHeight;
  const thumbTop = Math.round((scrollTop / maxScroll) * thumbTravel);
  const page = Math.round(height * 0.8);

  const scrollToThumb = (railY: number): void => {
    const offset = grabOffset.current;
    if (offset === null || thumbTravel <= 0) return;

    scrollTo(view, (clamp(railY - offset, 0, thumbTravel) / thumbTravel) * maxScroll);
  };

  const grabRail = (event: CrPointerEvent): void => {
    const onThumb = event.localY >= thumbTop && event.localY < thumbTop + thumbHeight;
    grabOffset.current = onThumb ? event.localY - thumbTop : thumbHeight / 2;
    scrollToThumb(event.localY);
  };

  const dragRail = (event: CrPointerEvent): void => scrollToThumb(event.localY);

  const releaseRail = (): void => {
    grabOffset.current = null;
  };

  return (
    <box className="scrollBar" style={{ width, height }}>
      <ArrowButton direction={EArrowDirection.Up} size={width} dim={scrollTop <= 0} onPress={() => scrollTo(view, Math.max(0, scrollTop - page))} />
      <box
        className="scrollRail"
        style={{ width, height: trackHeight, marginTop: 4, marginBottom: 4 }}
        onPointerDown={grabRail}
        onPointerMove={dragRail}
        onPointerUp={releaseRail}
      >
        <box className="scrollTrack" style={{ width: trackWidth, height: trackHeight, borderRadius: trackWidth }}>
          <box className="scrollThumb" style={{ top: thumbTop, width: trackWidth, height: thumbHeight, borderRadius: trackWidth }} />
        </box>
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
