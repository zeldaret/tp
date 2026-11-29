import { EMenuKey } from "@/types/input";
import type { TBox } from "@/types/layout";
import { EInstallPhase } from "@/types/modBrowser";
import type { TCatalogInstall, TCatalogLink } from "@/types/modBrowser";
import { EParchmentTone } from "@/types/panels";
import { Parchment } from "@/components/panels/Parchment";
import { installProgress } from "@/utils/modBrowser/installProgress";
import { urlHost } from "@/utils/modBrowser/urlHost";

export interface ILinkInstallProps {
  box: TBox;
  link: TCatalogLink;
  install: TCatalogInstall;
  onInstall: () => void;
  onCancel: () => void;
}

export function LinkInstall({ box, link, install, onInstall, onCancel }: ILinkInstallProps) {
  const ownInstall = install.target === link.value;
  const busy = install.phase === EInstallPhase.Downloading;
  const done = ownInstall && install.phase === EInstallPhase.Done;

  return (
    <Parchment box={box} title="Install From Link" fadeKey={link.value}>
      <Parchment.Row label="FROM">{urlHost(link.value)}</Parchment.Row>
      <Parchment.Row label="CHECKSUM" tone={link.verified ? EParchmentTone.Good : EParchmentTone.Plain}>
        {link.verified ? "Checked after download" : "Not provided"}
      </Parchment.Row>
      <Parchment.Divider />
      <Parchment.Text small>{link.value}</Parchment.Text>
      <Parchment.Text tone={EParchmentTone.Note}>Files from links are not reviewed by couragereborn.com. Only install mods from people you trust.</Parchment.Text>
      {ownInstall && busy && <Parchment.Text tone={EParchmentTone.Note}>{installProgress(install)}</Parchment.Text>}
      {done && <Parchment.Text>{`${install.name} is installed. Find it in the Mods tab.`}</Parchment.Text>}
      <Parchment.Footer>
        {!busy && !done && <Parchment.Hint action={EMenuKey.Confirm} label="INSTALL MOD" onPress={onInstall} />}
        <Parchment.Hint action={EMenuKey.Back} label={done ? "DONE" : "CANCEL"} onPress={onCancel} />
      </Parchment.Footer>
    </Parchment>
  );
}
