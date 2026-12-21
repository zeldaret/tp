import type { CrElement } from "@getcreact/creact";
import type { TBox } from "@/types/layout";
import { ECatalogModStatus } from "@/types/modBrowser";
import type { TCatalogDetail } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import { ScrollBar } from "@/components/lists/ScrollBar";
import { versionMeta } from "@/utils/modBrowser/versionMeta";
import { catalogStatusTags } from "./catalogStatusText";
import { ModGallery } from "./ModGallery";
import "./modDetail.css";

export interface IModDetailProps {
  box: TBox;
  mod: TCatalogDetail;
  status: ECatalogModStatus;
  font: number;
  titleFont: number;
  galleryIndex: number;
  view: CrElement | null;
  onView: (handle: CrElement | null) => void;
  onGallery: (index: number) => void;
}

export function ModDetail({ box, mod, status, font, titleFont, galleryIndex, view, onView, onGallery }: IModDetailProps) {
  const { px } = useUiScale();
  const barWidth = px(20);
  const contentWidth = box.width - barWidth - px(16);
  const small = Math.round(font * 0.82);
  const statusTag = catalogStatusTags[status];
  const sectionStyle = { fontSize: small, letterSpacing: px(3), marginTop: px(28), marginBottom: px(10) };

  return (
    <box className="modDetail" style={{ left: box.left, top: box.top, width: box.width, height: box.height }}>
      <box className="modDetailView" style={{ width: contentWidth, height: box.height }} ref={onView}>
        <box className="modDetailContent" style={{ width: contentWidth, paddingBottom: px(24) }}>
          <ModGallery images={mod.gallery} selected={galleryIndex} width={contentWidth} onSelect={onGallery} />
          <box className="modDetailTitleRow" style={{ marginTop: px(20) }}>
            <text className="modDetailTitle" style={{ fontSize: titleFont, letterSpacing: px(3) }}>
              {mod.name.toUpperCase()}
            </text>
            {mod.official && (
              <text className="modDetailBadge modDetailBadgeOfficial" style={{ fontSize: small, marginLeft: px(14), paddingLeft: px(8), paddingRight: px(8), borderRadius: px(4) }}>
                OFFICIAL
              </text>
            )}
            {statusTag && (
              <text className="modDetailBadge modDetailBadgeStatus" style={{ fontSize: small, marginLeft: px(14), paddingLeft: px(8), paddingRight: px(8), borderRadius: px(4) }}>
                {statusTag}
              </text>
            )}
          </box>
          <text className="modDetailSummary" style={{ fontSize: font, marginTop: px(10) }}>
            {mod.summary}
          </text>
          <box className="modDetailMeta" style={{ marginTop: px(14) }}>
            <text className="modDetailAuthor" style={{ fontSize: small }}>
              {mod.author}
            </text>
            <text className="modDetailDim" style={{ fontSize: small, marginLeft: px(10), marginRight: px(10) }}>
              ·
            </text>
            <text className="modDetailCategory" style={{ fontSize: small }}>
              {mod.category.toUpperCase()}
            </text>
          </box>
          {mod.labels.length > 0 && (
            <box className="modDetailChips" style={{ marginTop: px(12), gap: px(8) }}>
              {mod.labels.map((label) => (
                <text key={label} className="modDetailChip" style={{ fontSize: small, paddingLeft: px(10), paddingRight: px(10), paddingTop: px(3), paddingBottom: px(3), borderRadius: px(12) }}>
                  {label}
                </text>
              ))}
            </box>
          )}
          {mod.description.length > 0 && (
            <text className="modDetailSection" style={sectionStyle}>
              DESCRIPTION
            </text>
          )}
          {mod.description.map((paragraph, index) => (
            <text key={index} className="modDetailParagraph" style={{ fontSize: font, marginBottom: px(10), lineHeight: `${Math.round(font * 1.45)}px` }}>
              {paragraph}
            </text>
          ))}
          {mod.requirements.length > 0 && (
            <text className="modDetailSection" style={sectionStyle}>
              REQUIREMENTS
            </text>
          )}
          {mod.requirements.map((requirement) => (
            <text key={requirement} className="modDetailParagraph" style={{ fontSize: font, marginBottom: px(6) }}>
              {`- ${requirement}`}
            </text>
          ))}
          {mod.versions.length > 0 && (
            <text className="modDetailSection" style={sectionStyle}>
              VERSIONS
            </text>
          )}
          {mod.versions.map((version) => (
            <box key={version.version} className="modDetailVersion" style={{ paddingTop: px(10), paddingBottom: px(10) }}>
              <box className="modDetailVersionHead">
                <text className="modDetailVersionName" style={{ fontSize: font }}>
                  {`v${version.version}`}
                </text>
                <text className="modDetailDim" style={{ fontSize: small, marginLeft: px(14) }}>
                  {versionMeta(version)}
                </text>
              </box>
              {version.changelog.map((line, index) => (
                <text key={index} className="modDetailParagraph" style={{ fontSize: small, marginTop: px(4) }}>
                  {`- ${line}`}
                </text>
              ))}
            </box>
          ))}
        </box>
      </box>
      <box className="modDetailBar" style={{ left: box.width - barWidth, top: 0 }}>
        <ScrollBar view={view} width={barWidth} height={box.height} />
      </box>
    </box>
  );
}
