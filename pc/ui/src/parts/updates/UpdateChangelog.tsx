import type { TBox } from "@/types/layout";
import type { TUpdatesLayout, TUpdateState } from "@/types/updates";
import { useUiScale } from "@/hooks";
import { List } from "@/components/lists/List";
import { Panel } from "@/components/panels/Panel";
import { panelBody } from "@/utils/panels/panelBody";
import { ReleaseEntry } from "./ReleaseEntry";

export interface IUpdateChangelogProps {
  box: TBox;
  layout: TUpdatesLayout;
  state: TUpdateState | null;
}

export function UpdateChangelog({ box, layout, state }: IUpdateChangelogProps) {
  const body = panelBody(useUiScale(), box, true);

  return (
    <Panel box={box} title="Changelog">
      <List box={{ left: 0, top: 0, width: body.width, height: body.height }} gap={layout.entryGap}>
        {(rowWidth) =>
          (state?.releases ?? []).map((release) => (
            <ReleaseEntry key={release.version} release={release} width={rowWidth} font={layout.font} installed={release.version === state?.current} />
          ))
        }
      </List>
    </Panel>
  );
}
