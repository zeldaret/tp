import type { TCrashLayout, TCrashLink } from "@/types/report";
import { ReportLink } from "@/parts/report/ReportLink";
import "./crashLinks.css";

export interface ICrashLinksProps {
  layout: TCrashLayout;
  links: readonly TCrashLink[];
  focus: number | null;
  onFocus: (index: number) => void;
}

export function CrashLinks({ layout, links, focus, onFocus }: ICrashLinksProps) {
  return (
    <box className="crashLinks" style={{ marginTop: layout.linkGap }}>
      {links.map((link, index) => (
        <ReportLink
          key={link.label}
          height={layout.linkHeight}
          font={layout.linkFont}
          label={link.label}
          quiet={link.quiet}
          selected={focus === index}
          onHover={() => onFocus(index)}
          onPress={link.onPress}
        />
      ))}
    </box>
  );
}
