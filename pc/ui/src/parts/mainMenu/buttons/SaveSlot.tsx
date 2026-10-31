import { GlossyHeart } from "./GlossyHeart";
import { SaveSlotSkeleton } from "./SaveSlotSkeleton";
import { useUiScale } from "@/hooks";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import "./saveSlot.css";

const heartsPerRow = 10;
const ink = "#e4e2dc";
const saveBlueColor = "#b4bcf4";
const saveTimeGreenColor = "#b6d97c";

function pad(value: number): string {
  return String(value).padStart(2, "0");
}

function formatSavedAt(iso: string | null): string {
  if (!iso) return "";

  const date = new Date(iso);
  if (Number.isNaN(date.getTime())) return "";

  return `${pad(date.getDate())}/${pad(date.getMonth() + 1)}/${date.getFullYear()} ${pad(date.getHours())}:${pad(date.getMinutes())}`;
}

function formatPlayTime(hours: number): string {
  const whole = Math.floor(hours);
  const minutes = Math.min(59, Math.round((hours - whole) * 60));

  return `${whole}:${pad(minutes)}`;
}

export function SaveSlot() {
  const { save, saveLoading } = useMenu();
  const { px } = useUiScale();
  if (saveLoading) return <SaveSlotSkeleton />;
  if (!save) return null;

  const labelWidth = px(252);
  const labelGap = px(25);
  const heartSize = px(28);
  const heartSpacing = px(38);
  const largeFont = px(29);
  const smallFont = px(22);
  const separatorWidth = px(562);
  const separatorHeight = Math.max(1, px(1));

  const label = (text: string, size: number, color: string, letterSpacing: number) => (
    <text
      className="saveSlotText saveSlotLabel"
      style={{ width: labelWidth, fontSize: size, letterSpacing, color, marginRight: labelGap }}
    >
      {text}
    </text>
  );

  const value = (text: string, color: string) => (
    <text className="saveSlotText" style={{ fontSize: largeFont, letterSpacing: px(3), color }}>
      {text}
    </text>
  );

  const heartRow = (row: number) => {
    const count = Math.max(0, Math.min(heartsPerRow, save.hearts - row * heartsPerRow));

    return (
      <box className="saveSlotHearts" style={{ height: heartSize }}>
        {Array.from({ length: count }, (_, i) => (
          <box key={i} className="saveSlotHeart" style={{ width: heartSpacing }}>
            <GlossyHeart size={heartSize} />
          </box>
        ))}
      </box>
    );
  };

  const separator = <box className="saveSlotSeparator" style={{ width: separatorWidth, height: separatorHeight }} />;

  return (
    <box className="saveSlot">
      <box className="saveSlotRow" style={{ height: px(31) }}>
        {label(save.name ?? "", largeFont, ink, px(1))}
        {heartRow(0)}
      </box>
      <box className="saveSlotRow" style={{ height: px(27) }}>
        {label(save.location ?? "", smallFont, ink, px(3))}
        {heartRow(1)}
      </box>
      {separator}
      <box className="saveSlotRow" style={{ height: px(36) }}>
        {label("Save time", smallFont, saveBlueColor, px(2))}
        {value(formatSavedAt(save.lastPlayedISO), saveBlueColor)}
      </box>
      {separator}
      <box className="saveSlotRow" style={{ height: px(38) }}>
        {label("Total play time", smallFont, saveTimeGreenColor, px(2))}
        {value(formatPlayTime(save.hours), saveTimeGreenColor)}
      </box>
    </box>
  );
}
