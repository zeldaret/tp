import type { TScreenshot } from "@/types/screenshots";
import { formatSavedAt } from "@/utils/format/formatSavedAt";

export function screenshotDate(screenshot: TScreenshot): string {
  return formatSavedAt(new Date(screenshot.timestamp).toISOString());
}
