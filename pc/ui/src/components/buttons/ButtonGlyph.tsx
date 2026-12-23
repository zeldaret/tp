import { EGlyphKind } from "@/types/input";
import "./buttonGlyph.css";

export interface IButtonGlyphProps {
  kind: EGlyphKind;
  text: string;
  size: number;
}

export function ButtonGlyph({ kind, text, size }: IButtonGlyphProps) {
  if (kind === EGlyphKind.Key) {
    return (
      <box
        className="buttonGlyph buttonGlyphKey"
        style={{
          height: size,
          minWidth: size * 1.5,
          borderRadius: size * 0.22,
          paddingLeft: size * 0.28,
          paddingRight: size * 0.28,
        }}
      >
        <text className="buttonGlyphLetter" style={{ fontSize: size * 0.46 }}>
          {text}
        </text>
      </box>
    );
  }

  if (kind === EGlyphKind.Cross) {
    const bar = { width: size * 0.5, height: Math.max(2, size * 0.09), borderRadius: size };

    return (
      <box className="buttonGlyph" style={{ width: size, height: size, borderRadius: size }}>
        <box className="buttonGlyphBar" style={{ ...bar, transform: "rotate(45deg)" }} />
        <box className="buttonGlyphBar" style={{ ...bar, transform: "rotate(-45deg)" }} />
      </box>
    );
  }

  if (kind === EGlyphKind.Triangle) {
    const mark = size * 0.52;

    return (
      <box className="buttonGlyph" style={{ width: size, height: size, borderRadius: size }}>
        <svg viewBox="0 0 20 18" style={{ width: mark, height: mark * 0.9 }}>
          <path d="M 10 2 L 18 16 L 2 16 Z" fill="none" stroke="#26231a" strokeWidth={2.6} strokeLinejoin="round" />
        </svg>
      </box>
    );
  }

  if (kind === EGlyphKind.Square) {
    const side = size * 0.44;

    return (
      <box className="buttonGlyph" style={{ width: size, height: size, borderRadius: size }}>
        <box className="buttonGlyphRing" style={{ width: side, height: side, borderWidth: Math.max(2, size * 0.08) }} />
      </box>
    );
  }

  if (kind === EGlyphKind.Circle) {
    const ring = size * 0.48;

    return (
      <box className="buttonGlyph" style={{ width: size, height: size, borderRadius: size }}>
        <box
          className="buttonGlyphRing"
          style={{ width: ring, height: ring, borderRadius: ring, borderWidth: Math.max(2, size * 0.08) }}
        />
      </box>
    );
  }

  return (
    <box className="buttonGlyph" style={{ width: size, height: size, borderRadius: size }}>
      <text className="buttonGlyphLetter" style={{ fontSize: size * 0.6 }}>
        {text}
      </text>
    </box>
  );
}
