import { useEffect, useRef, useState } from "react";
import type { CrNodeHandle } from "creact";
import type { TLockupFrame, TPressStartLayout } from "@/types/pressStart";
import { hasDirectEngine, setDirectProps } from "@/engine/directProps";
import { useUiScale } from "@/hooks";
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

  const { px } = useUiScale();
  const frame = frameRef.current;
  const titleFont = px(124);
  const titleSpacing = px(20);
  const subtitleFont = px(28);
  const subtitleSpacing = px(30);
  const rule = { width: px(150), height: Math.max(1, px(1)) };
  const diamond = {
    width: px(9),
    height: px(9),
    marginLeft: px(18),
    marginRight: px(18),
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
          style={{ filter: `drop-shadow(0 0 ${px(26)}px #c9a84c)` }}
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
          <box className="titleLockupTitle" style={{ width: px(1200), height: px(150) }}>
            <text
              className="titleLockupWord"
              style={{
                ...word,
                textShadow: `0 0 ${px(46)}px rgba(201, 168, 76, 0.55), 0 ${px(2)}px 0 rgba(0, 0, 0, 0.6)`,
              }}
            >
              {courage_title}
            </text>
            <box className="titleLockupGlint">
              <text
                className="titleLockupWord titleLockupWordLit"
                style={{ ...word, textShadow: `0 0 ${px(8)}px rgba(255, 255, 255, 0.75)` }}
              >
                {courage_title}
              </text>
            </box>
          </box>
          <box className="titleLockupSubtitleRow" style={{ marginTop: px(14) }}>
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
