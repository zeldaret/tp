import "./reportCrest.css";

const brokenShift = 0.042;
const brokenLift = 0.011;
const brokenAngle = 3;

export interface IReportCrestProps {
  size: number;
  broken: boolean;
}

export function ReportCrest({ size, broken }: IReportCrestProps) {
  const shift = broken ? Math.max(2, Math.round(size * brokenShift)) : 0;
  const lift = broken ? Math.round(size * brokenLift) : 0;
  const angle = broken ? brokenAngle : 0;
  const half = { width: size, height: size };

  return (
    <box className="reportCrest" style={half}>
      <box
        className={broken ? "reportCrestGlow reportCrestGlowBroken" : "reportCrestGlow"}
        style={{ left: -Math.round(size / 2), top: -Math.round(size / 2), width: size * 2, height: size * 2 }}
      />
      <image className="reportCrestHalf" src="images/crest-left.png" style={{ ...half, transform: `translate(${-shift}px, ${lift}px) rotate(${-angle}deg)` }} />
      <image className="reportCrestHalf" src="images/crest-right.png" style={{ ...half, transform: `translate(${shift}px, ${-lift}px) rotate(${angle}deg)` }} />
    </box>
  );
}
