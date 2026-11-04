import { useUiScale } from "@/hooks";
import { useMenu } from "@/hooks/mainMenu/useMenu";
import { SaveSummary } from "@/components/saves/SaveSummary";
import { SaveSlotSkeleton } from "./SaveSlotSkeleton";

export function SaveSlot() {
  const { save, saveLoading } = useMenu();
  const { scale } = useUiScale();
  if (saveLoading) return <SaveSlotSkeleton />;
  if (!save) return null;

  return <SaveSummary save={save} size={scale} />;
}
