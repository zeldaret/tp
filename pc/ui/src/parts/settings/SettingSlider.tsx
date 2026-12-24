import { useState } from "react";
import type { CrPointerEvent } from "@getcreact/creact";
import type { TSliderItem } from "@/types/settings";
import { useUiScale } from "@/hooks";
import { clamp } from "@/utils/math/clamp";
import { quantize } from "@/utils/math/quantize";
import { formatSlider } from "@/utils/settings/formatSlider";
import "./settingSlider.css";

export interface ISettingSliderProps {
  item: TSliderItem;
  value: number;
  width: number;
  height: number;
  rowHeight: number;
  font: number;
  selected: boolean;
  onChange: (value: number) => void;
  onDrag?: (dragging: boolean) => void;
}

export function SettingSlider({ item, value, width, height, rowHeight, font, selected, onChange, onDrag }: ISettingSliderProps) {
  const { px } = useUiScale();
  const [dragValue, setDragValue] = useState<number | null>(null);
  const shownValue = dragValue ?? value;

  const readoutWidth = Math.round(Math.max(px(76), width * 0.2));
  const gap = px(14);
  const trackWidth = width - readoutWidth - gap;
  const trackHeight = Math.max(6, Math.round(rowHeight * 0.24));
  const innerWidth = trackWidth - 2;
  const ratio = item.max > item.min ? clamp((shownValue - item.min) / (item.max - item.min), 0, 1) : 0;
  const fillWidth = Math.round(innerWidth * ratio);
  const markerWidth = Math.round(trackHeight * 1.25);
  const markerHeight = Math.round(trackHeight * 2.1);
  const trackRadius = Math.max(1, Math.round(trackHeight / 3));

  const valueAt = (event: CrPointerEvent): number =>
    quantize(item.min + (clamp(event.localX - 1, 0, innerWidth) / innerWidth) * (item.max - item.min), item.min, item.max, item.step);

  const grab = (event: CrPointerEvent): void => {
    const next = valueAt(event);
    setDragValue(next);
    onDrag?.(true);
    if (item.preview && next !== value) onChange(next);
  };

  const drag = (event: CrPointerEvent): void => {
    if (dragValue === null) return;

    const next = valueAt(event);
    if (next === dragValue) return;

    setDragValue(next);
    if (item.preview) onChange(next);
  };

  const release = (): void => {
    if (dragValue === null) return;

    if (dragValue !== value) onChange(dragValue);
    setDragValue(null);
    onDrag?.(false);
  };

  return (
    <box className="settingSlider" style={{ width, height }}>
      <box
        className="settingSliderHit"
        style={{ width: trackWidth, height }}
        onPointerDown={grab}
        onPointerMove={drag}
        onPointerUp={release}
      >
        <box
          className={selected ? "settingSliderTrack settingSliderTrackOn" : "settingSliderTrack"}
          style={{ top: Math.round((height - trackHeight) / 2), width: trackWidth, height: trackHeight, borderRadius: trackRadius }}
        >
          <box className="settingSliderFill" style={{ width: fillWidth, height: trackHeight - 2, borderRadius: Math.max(1, trackRadius - 1) }} />
        </box>
        <svg
          className={selected ? "settingSliderMarker" : "settingSliderMarker settingSliderMarkerIdle"}
          viewBox="0 0 10 18"
          style={{ left: Math.round(1 + fillWidth - markerWidth / 2), top: Math.round((height - markerHeight) / 2), width: markerWidth, height: markerHeight }}
        >
          <path
            d="M 1 1 L 9 1 L 5 9 L 9 17 L 1 17 L 5 9 Z"
            fill="#f6e7b4"
            stroke="#2a2314"
            strokeWidth={1}
            strokeLinejoin="round"
          />
        </svg>
      </box>
      <text
        className={selected ? "settingSliderValue settingSliderValueOn" : "settingSliderValue"}
        style={{ width: readoutWidth, marginLeft: gap, fontSize: Math.round(font * 0.88) }}
      >
        {formatSlider(item, shownValue)}
      </text>
    </box>
  );
}
