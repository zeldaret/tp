import type { CrElement } from "@getcreact/creact";
import { ECatalogModStatus } from "@/types/modBrowser";
import type { TCatalogRow } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import { useScrollIntoView } from "@/hooks/lists/useScrollIntoView";
import { formatCount } from "@/utils/format/formatCount";
import { catalogStatusTags } from "./catalogStatusText";
import { ModImage } from "./ModImage";
import "./phoneModCard.css";

const coverSourceWidth = 384;

const statusTones: Readonly<Record<ECatalogModStatus, string>> = {
  [ECatalogModStatus.Available]: "",
  [ECatalogModStatus.Installing]: "phoneModCardStatusBusy",
  [ECatalogModStatus.Installed]: "phoneModCardStatusGood",
  [ECatalogModStatus.Outdated]: "phoneModCardStatusUpdate",
  [ECatalogModStatus.Manual]: "phoneModCardStatusManual",
};

export interface IPhoneModCardProps {
  row: TCatalogRow;
  width: number;
  height: number;
  coverWidth: number;
  font: number;
  smallFont: number;
  focused: boolean;
  view: CrElement | null;
  onHover: () => void;
  onOpen: () => void;
}

export function PhoneModCard({ row, width, height, coverWidth, font, smallFont, focused, view, onHover, onOpen }: IPhoneModCardProps) {
  const { px } = useUiScale();
  const scrollRef = useScrollIntoView(focused, view);
  const { mod, status } = row;
  const badgeFont = Math.round(smallFont * 0.8);
  const badgeStyle = { fontSize: badgeFont, paddingLeft: px(7), paddingRight: px(7), borderRadius: px(4), marginRight: px(6) };
  const statusTag = catalogStatusTags[status];

  return (
    <box
      ref={scrollRef}
      className={focused ? "phoneModCard phoneModCardFocused" : "phoneModCard"}
      style={{ width, height, borderRadius: px(12) }}
      onPointerEnter={onHover}
      onClick={onOpen}
    >
      <box className="phoneModCardCover" style={{ width: coverWidth, height }}>
        <ModImage image={mod.cover} sourceWidth={coverSourceWidth} width={coverWidth} height={height} />
        <box className="phoneModCardBadges" style={{ top: px(8), left: px(8) }}>
          {mod.official && (
            <text className="phoneModCardBadge phoneModCardBadgeOfficial" style={badgeStyle}>
              OFFICIAL
            </text>
          )}
          {mod.adult && (
            <text className="phoneModCardBadge phoneModCardBadgeAdult" style={badgeStyle}>
              18+
            </text>
          )}
        </box>
      </box>
      <box className="phoneModCardBody" style={{ paddingLeft: px(16), paddingRight: px(16), paddingTop: px(12), paddingBottom: px(12) }}>
        <text className={focused ? "phoneModCardName phoneModCardNameFocused" : "phoneModCardName"} style={{ fontSize: font }}>
          {mod.name}
        </text>
        <text className="phoneModCardByline" style={{ fontSize: smallFont, marginTop: px(4) }}>
          {`${mod.author} · ${mod.category}`}
        </text>
        <text className="phoneModCardSummary" style={{ fontSize: smallFont, marginTop: px(4) }}>
          {mod.summary}
        </text>
        <box className="phoneModCardFooter" style={{ marginTop: px(6) }}>
          <text className="phoneModCardDim" style={{ fontSize: smallFont }}>
            {`${formatCount(mod.downloads)} downloads`}
          </text>
          <box className="phoneModCardSpacer" />
          {statusTag && (
            <text className={`phoneModCardStatus ${statusTones[status]}`} style={{ fontSize: smallFont, marginLeft: px(12) }}>
              {statusTag}
            </text>
          )}
        </box>
      </box>
    </box>
  );
}
