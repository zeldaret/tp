import type { TPhoneContinueLayout } from "@/types/mainMenu";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import { PhoneSaveSummary } from "./PhoneSaveSummary";
import "./phoneSaveSummary.css";
import "./saveSlotSkeleton.css";

const skeletonBars = [0.45, 0.62, 0.86];

export interface IPhoneSaveSlotProps {
  layout: TPhoneContinueLayout;
}

export function PhoneSaveSlot({ layout }: IPhoneSaveSlotProps) {
  const { save, saveLoading } = useMenu();
  const barHeight = layout.skeletonBar;

  if (saveLoading) {
    return (
      <box className="phoneSaveSummarySkeleton" style={{ width: layout.innerWidth, gap: layout.statsGap }}>
        {skeletonBars.map((share) => (
          <box
            key={share}
            className="saveSlotSkeletonBar"
            style={{ width: Math.round(layout.innerWidth * share), height: barHeight, borderRadius: Math.round(barHeight / 2) }}
          />
        ))}
      </box>
    );
  }
  if (!save) return null;

  return <PhoneSaveSummary save={save} layout={layout} />;
}
