import {TTwilightMote} from "@/types/rainfallMark";

export interface ITwilightMoteProps {
  mote: TTwilightMote;
  unit: number;
  startMs: number;
}


export function TwilightMote({ mote, unit, startMs }: ITwilightMoteProps) {
  const side = Math.max(2, Math.round(mote.size * unit));
  return (
    <box
      className="twilightMote"
      style={{
        left: Math.round(mote.x * unit),
        top: Math.round(mote.y * unit),
        width: side,
        height: side,
        backgroundColor: mote.color,
        animationDelay: `${startMs + mote.delayMs}ms`,
      }}
    />
  );
}
