import type { TLatestSave } from "@/types/saves";
import { useSaveFiles } from "@/hooks/saves/useSaveFiles";
import { newestSlot } from "@/utils/saves/newestSlot";

export function useLatestSave(): TLatestSave {
  const files = useSaveFiles();
  if (!files) return { loading: true, save: null };

  return { loading: false, save: newestSlot(files) };
}
