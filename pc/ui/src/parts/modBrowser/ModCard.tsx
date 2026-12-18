import { ECatalogModStatus } from "@/types/modBrowser";
import type { TCatalogRow } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import { formatCount } from "@/utils/format/formatCount";
import { catalogStatusTags } from "./catalogStatusText";
import { ModImage } from "./ModImage";
import "./modCard.css";

const coverSourceWidth = 640;

const statusTones: Readonly<Record<ECatalogModStatus, string>> = {
  [ECatalogModStatus.Available]: "",
  [ECatalogModStatus.Installing]: "modCardStatusBusy",
  [ECatalogModStatus.Installed]: "modCardStatusGood",
  [ECatalogModStatus.Outdated]: "modCardStatusUpdate",
  [ECatalogModStatus.Manual]: "modCardStatusManual",
};

export interface IModCardProps {
  row: TCatalogRow;
  width: number;
  height: number;
  coverHeight: number;
  font: number;
  focused: boolean;
  onHover: () => void;
  onOpen: () => void;
}

export function ModCard({ row, width, height, coverHeight, font, focused, onHover, onOpen }: IModCardProps) {
  const { px } = useUiScale();
  const { mod, status } = row;
  const pad = px(14);
  const coverInset = px(5);
  const small = Math.round(font * 0.78);
  const statusTag = catalogStatusTags[status];

  return (
    <box className={focused ? "modCard modCardFocused" : "modCard"} style={{ width, height, borderRadius: px(12) }} onPointerEnter={onHover} onClick={onOpen}>
      <box className="modCardCover" style={{ width, height: coverHeight, paddingTop: coverInset, paddingLeft: coverInset, paddingRight: coverInset }}>
        <ModImage image={mod.cover} sourceWidth={coverSourceWidth} width={width - coverInset * 2} height={coverHeight - coverInset} />
      </box>
      <box className="modCardBadges" style={{ top: px(8), left: px(8), right: px(8) }}>
        <box className="modCardBadgeGroup">
          {mod.official && (
            <text className="modCardBadge modCardBadgeOfficial" style={{ fontSize: small, paddingLeft: px(7), paddingRight: px(7), borderRadius: px(4), marginRight: px(6) }}>
              OFFICIAL
            </text>
          )}
          {mod.adult && (
            <text className="modCardBadge modCardBadgeAdult" style={{ fontSize: small, paddingLeft: px(7), paddingRight: px(7), borderRadius: px(4) }}>
              18+
            </text>
          )}
        </box>
        {mod.latestVersion && (
          <text className="modCardVersion" style={{ fontSize: small, paddingLeft: px(7), paddingRight: px(7), borderRadius: px(4) }}>
            {`v${mod.latestVersion}`}
          </text>
        )}
      </box>
      <box className="modCardBody" style={{ paddingLeft: pad, paddingRight: pad, paddingTop: px(10), paddingBottom: px(10) }}>
        <text className={focused ? "modCardName modCardNameFocused" : "modCardName"} style={{ fontSize: font }}>
          {mod.name}
        </text>
        <box className="modCardByline" style={{ marginTop: px(4) }}>
          <text className="modCardAuthor" style={{ fontSize: small }}>
            {mod.author}
          </text>
          <text className="modCardDim" style={{ fontSize: small, marginLeft: px(6), marginRight: px(6) }}>
            ·
          </text>
          <text className="modCardCategory" style={{ fontSize: small }}>
            {mod.category}
          </text>
        </box>
        <text className="modCardSummary" style={{ fontSize: small, marginTop: px(6), height: Math.round(small * 2.6), lineHeight: `${Math.round(small * 1.3)}px` }}>
          {mod.summary}
        </text>
        <box className="modCardFooter" style={{ marginTop: px(8), paddingTop: px(8) }}>
          <text className="modCardDim" style={{ fontSize: small }}>
            {`${formatCount(mod.downloads)} downloads`}
          </text>
          <text className="modCardLikes" style={{ fontSize: small, marginLeft: px(12) }}>
            {`${formatCount(mod.likes)} ${mod.likes === 1 ? "like" : "likes"}`}
          </text>
          <box className="modCardSpacer" />
          {statusTag && (
            <text className={`modCardStatus ${statusTones[status]}`} style={{ fontSize: small }}>
              {statusTag}
            </text>
          )}
        </box>
      </box>
    </box>
  );
}
