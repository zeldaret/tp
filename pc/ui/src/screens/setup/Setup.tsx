import { useState } from "react";
import { EDispatchType } from "@/types/bridge";
import { ERoute } from "@/types/router";
import { EAssetSourceMode, ESetupAction } from "@/types/setup";
import { useAppBridge } from "@/bridge/useAppBridge";
import { useGameVersion, useUiScale } from "@/hooks";
import { useSetupState } from "@/hooks/setup/useSetupState";
import { useRouter } from "@/router/routerContext";
import { SetupMark } from "@/parts/setup/SetupMark";
import { SetupPanel } from "@/parts/setup/SetupPanel";
import { setupLayout } from "@/parts/setup/setupLayout";
import "./setup.css";

export function Setup() {
  const router = useRouter();
  const bridge = useAppBridge();
  const version = useGameVersion();
  const setup = useSetupState();
  const layout = setupLayout(useUiScale());
  const [leaving, setLeaving] = useState(false);

  const act = (action: ESetupAction): void => {
    if (action === ESetupAction.Browse) bridge.dispatch({ type: EDispatchType.SetupBrowse });
    else if (action === ESetupAction.BrowseFolder) bridge.dispatch({ type: EDispatchType.SetupBrowseFolder });
    else if (action === ESetupAction.Back) bridge.dispatch({ type: EDispatchType.SetupBack });
    else if (action === ESetupAction.Continue) setLeaving(true);
    else if (action === ESetupAction.Quit) bridge.dispatch({ type: EDispatchType.GameExit });
    else if (action === ESetupAction.ModeDisc) bridge.dispatch({ type: EDispatchType.SetupExtract, path: setup?.path ?? "", mode: EAssetSourceMode.DiscImage });
    else if (action === ESetupAction.ModeExtractedUnswapped) bridge.dispatch({ type: EDispatchType.SetupExtract, path: setup?.path ?? "", mode: EAssetSourceMode.ExtractedUnswapped });
    else bridge.dispatch({ type: EDispatchType.SetupExtract, path: setup?.path ?? "", mode: EAssetSourceMode.ExtractedSwapped });
  };

  const land = (): void => {
    bridge.dispatch({ type: EDispatchType.SetupFinish });
    router.replace(ERoute.Studio);
  };

  return (
    <box className="setup">
      <box className={leaving ? "setupContent setupContentOut" : "setupContent"}>
        <box className="setupGlow" />
        <box className="setupLabel" style={{ top: layout.labelTop }}>
          <text className="setupLabelText" style={{ fontSize: layout.labelFont, letterSpacing: layout.labelSpacing }}>
            INSTALLATION
          </text>
        </box>
        {setup && <SetupPanel layout={layout} setup={setup} locked={leaving} onAction={act} />}
        <text className="setupVersion" style={{ fontSize: layout.versionFont, right: layout.versionRight, bottom: layout.versionBottom }}>
          {version}
        </text>
      </box>
      <SetupMark layout={layout} flying={leaving} onLanded={land} />
    </box>
  );
}
