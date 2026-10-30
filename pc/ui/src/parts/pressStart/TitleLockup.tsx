import { useEffect, useRef, useState } from "react";
import type { CrNodeHandle } from "creact";
import type { TLockupFrame, TPressStartLayout } from "@/types/pressStart";
import { hasDirectEngine, setDirectProps } from "@/engine/directProps";
import { flightFrame, flightProps, restingFrame } from "./lockupFlight";
import "./titleLockup.css";

const courage_title = "COURAGE";
const reborn_subtitle = "REBORN";
const flightMS = 950;
const maxStepMS = 50;

export interface ITitleLockupProps {
  layout: TPressStartLayout;
  raised: boolean;
  startRaised?: boolean;
  onSettle?: (raised: boolean) => void;
}

export function TitleLockup({ layout, raised, startRaised = false, onSettle }: ITitleLockupProps) {
  const settledRef = useRef(startRaised);
  const flyingRef = useRef(false);
  const frameRef = useRef<TLockupFrame>(restingFrame(layout, startRaised));
  const layoutRef = useRef(layout);
  layoutRef.current = layout;
  const onSettleRef = useRef(onSettle);
  onSettleRef.current = onSettle;
  const crestRef = useRef<CrNodeHandle | null>(null);
  const wordsRef = useRef<CrNodeHandle | null>(null);
  const [, setRevision] = useState(0);

  if (!flyingRef.current && settledRef.current === raised) frameRef.current = restingFrame(layout, raised);

  useEffect(() => {
    if (settledRef.current === raised) return;

    const direct = hasDirectEngine();
    const from = frameRef.current;
    let raf = 0;
    let last = 0;
    let elapsed = 0;

    flyingRef.current = true;

    const loop = (now: number): void => {
      elapsed += last === 0 ? 0 : Math.min(maxStepMS, now - last);
      last = now;
      const t = Math.min(1, elapsed / flightMS);
      const frame = flightFrame(from, layoutRef.current, raised, t);
      frameRef.current = frame;

      if (direct) {
        setDirectProps(crestRef.current, flightProps(frame.crest, frame.crestOpacity));
        setDirectProps(wordsRef.current, flightProps(frame.words, frame.wordsOpacity));
      } else {
        setRevision((r) => (r + 1) & 0xffff);
      }

      if (t < 1) {
        raf = requestAnimationFrame(loop);
        return;
      }

      flyingRef.current = false;
      settledRef.current = raised;
      onSettleRef.current?.(raised);
    };

    raf = requestAnimationFrame(loop);

    return () => {
      cancelAnimationFrame(raf);
      flyingRef.current = false;
    };
  }, [raised]);

  const { u } = layout;
  const frame = frameRef.current;
  const titleFont = 124 * u;
  const titleSpacing = 20 * u;
  const subtitleFont = 28 * u;
  const subtitleSpacing = 30 * u;
  const rule = { width: Math.round(150 * u), height: Math.max(1, Math.round(u)) };
  const diamond = {
    width: Math.round(9 * u),
    height: Math.round(9 * u),
    marginLeft: Math.round(18 * u),
    marginRight: Math.round(18 * u),
  };
  const word = { fontSize: titleFont, letterSpacing: titleSpacing, paddingLeft: titleSpacing };

  return (
    <box className="titleLockup">
      <box
        ref={(handle: CrNodeHandle | null) => {
          crestRef.current = handle;
        }}
        className="titleLockupFlight"
        style={{ ...frame.crest, opacity: frame.crestOpacity }}
      >
        <image
          className={startRaised ? "titleLockupCrest" : "titleLockupCrest titleLockupCrestIn"}
          src="images/wolf.png"
          style={{ filter: `drop-shadow(0 0 ${Math.round(26 * u)}px #c9a84c)` }}
        />
      </box>
      <box
        ref={(handle: CrNodeHandle | null) => {
          wordsRef.current = handle;
        }}
        className="titleLockupFlight"
        style={{ ...frame.words, opacity: frame.wordsOpacity }}
      >
        <box className={startRaised ? "titleLockupWords" : "titleLockupWords titleLockupWordsIn"}>
          <box className="titleLockupTitle" style={{ width: Math.round(1200 * u), height: Math.round(150 * u) }}>
            <text
              className="titleLockupWord"
              style={{
                ...word,
                textShadow: `0 0 ${Math.round(46 * u)}px rgba(201, 168, 76, 0.55), 0 ${Math.round(2 * u)}px 0 rgba(0, 0, 0, 0.6)`,
              }}
            >
              {courage_title}
            </text>
            <box className="titleLockupGlint">
              <text
                className="titleLockupWord titleLockupWordLit"
                style={{ ...word, textShadow: `0 0 ${Math.round(8 * u)}px rgba(255, 255, 255, 0.75)` }}
              >
                {courage_title}
              </text>
            </box>
          </box>
          <box className="titleLockupSubtitleRow" style={{ marginTop: Math.round(14 * u) }}>
            <box className="titleLockupRuleLeft" style={rule} />
            <box className="titleLockupDiamond" style={diamond} />
            <text
              className="titleLockupSubtitle"
              style={{ fontSize: subtitleFont, letterSpacing: subtitleSpacing, paddingLeft: subtitleSpacing }}
            >
              {reborn_subtitle}
            </text>
            <box className="titleLockupDiamond" style={diamond} />
            <box className="titleLockupRuleRight" style={rule} />
          </box>
        </box>
      </box>
    </box>
  );
}
