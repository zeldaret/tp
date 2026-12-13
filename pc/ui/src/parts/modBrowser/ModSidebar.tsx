import type { TBox } from "@/types/layout";
import { ECatalogModStatus, ECompatibility, EInstallPhase } from "@/types/modBrowser";
import type { TCatalogDetail, TCatalogInstall, TCatalogInstalled } from "@/types/modBrowser";
import { useUiScale } from "@/hooks";
import { FrameButton } from "@/components/buttons/FrameButton";
import { formatCount } from "@/utils/format/formatCount";
import { installAction } from "@/utils/modBrowser/installAction";
import { installProgress } from "@/utils/modBrowser/installProgress";
import { latestVersion } from "@/utils/modBrowser/latestVersion";
import { sidebarDetails } from "@/utils/modBrowser/sidebarDetails";
import { catalogStatusNames, compatibilityNames } from "./catalogStatusText";
import { QrCode } from "./QrCode";
import "./modSidebar.css";

export interface IModSidebarProps {
  box: TBox;
  mod: TCatalogDetail;
  status: ECatalogModStatus;
  installed: TCatalogInstalled | undefined;
  install: TCatalogInstall;
  ready: boolean;
  gameVersion: string;
  font: number;
  buttonHeight: number;
  uninstallHeight: number;
  showQr: boolean;
  qrSize: number;
  onInstall: () => void;
  onUninstall: () => void;
}

export function ModSidebar({ box, mod, status, installed, install, ready, gameVersion, font, buttonHeight, uninstallHeight, showQr, qrSize, onInstall, onUninstall }: IModSidebarProps) {
  const { px } = useUiScale();
  const pad = px(20);
  const innerWidth = box.width - pad * 2;
  const small = Math.round(font * 0.82);
  const version = latestVersion(mod);
  const compatibility = version?.compatibility ?? ECompatibility.Unknown;
  const installLabel = ready ? installAction(mod, status, install) : undefined;
  const progress = install.target === mod.slug ? installProgress(install) : "";
  const manual = status === ECatalogModStatus.Manual;
  const canUninstall = installed && !manual && install.phase !== EInstallPhase.Downloading;
  const stats = [
    { label: "Downloads", value: formatCount(mod.downloads) },
    { label: "Likes", value: formatCount(mod.likes) },
    { label: "Views", value: formatCount(mod.views) },
  ];

  return (
    <box className="modSidebar" style={{ left: box.left, top: box.top, width: box.width, height: box.height, padding: pad, borderRadius: px(12) }}>
      <text className="modSidebarHeading" style={{ fontSize: small, letterSpacing: px(3) }}>
        {catalogStatusNames[status].toUpperCase()}
      </text>
      {!ready && (
        <text className="modSidebarProgress" style={{ fontSize: small, marginTop: px(8) }}>
          Loading details...
        </text>
      )}
      {progress && (
        <text className="modSidebarProgress" style={{ fontSize: font, marginTop: px(8) }}>
          {progress}
        </text>
      )}
      {installLabel && (
        <box className="modSidebarButton" style={{ marginTop: px(14) }}>
          <FrameButton width={innerWidth} height={buttonHeight} font={font} label={`${installLabel} v${mod.latestVersion}`} selected onPress={onInstall} />
        </box>
      )}
      {canUninstall && (
        <box className="modSidebarButton" style={{ marginTop: px(10) }}>
          <FrameButton width={innerWidth} height={uninstallHeight} font={small} label="Uninstall" danger selected={false} onPress={onUninstall} />
        </box>
      )}
      {manual && (
        <text className="modSidebarNote" style={{ fontSize: small, marginTop: px(10) }}>
          This mod was installed by hand, so it can't be updated from here. Remove it from the Mods tab if you want to reinstall it.
        </text>
      )}
      {compatibility === ECompatibility.NeedsNewerGame && (
        <text className="modSidebarWarning" style={{ fontSize: small, marginTop: px(10) }}>
          {`Needs Courage Reborn ${version?.gameVersion} or newer. You have ${gameVersion}.`}
        </text>
      )}
      <box className="modSidebarRow" style={{ marginTop: px(14) }}>
        <text className="modSidebarLabel" style={{ fontSize: small }}>
          Compatibility
        </text>
        <text className={compatibility === ECompatibility.Compatible ? "modSidebarValue modSidebarGood" : "modSidebarValue"} style={{ fontSize: small }}>
          {compatibilityNames[compatibility]}
        </text>
      </box>
      <box className="modSidebarStats" style={{ marginTop: px(14), paddingTop: px(12), paddingBottom: px(12) }}>
        {stats.map((stat) => (
          <box key={stat.label} className="modSidebarStat">
            <text className="modSidebarStatValue" style={{ fontSize: font }}>
              {stat.value}
            </text>
            <text className="modSidebarLabel" style={{ fontSize: Math.round(small * 0.9) }}>
              {stat.label}
            </text>
          </box>
        ))}
      </box>
      {sidebarDetails(mod).map((row) => (
        <box key={row.label} className="modSidebarRow" style={{ marginTop: px(8) }}>
          <text className="modSidebarLabel" style={{ fontSize: small }}>
            {row.label}
          </text>
          <text className="modSidebarValue" style={{ fontSize: small }}>
            {row.value}
          </text>
        </box>
      ))}
      {showQr && (
        <box className="modSidebarQr" style={{ marginTop: px(16) }}>
          <QrCode text={mod.pageUrl} size={qrSize} caption="Open this page on your phone" />
        </box>
      )}
    </box>
  );
}
