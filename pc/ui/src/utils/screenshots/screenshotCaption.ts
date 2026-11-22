import type { TScreenshot } from "@/types/screenshots";
import { formatFileSize } from "@/utils/format/formatFileSize";
import { screenshotDate } from "./screenshotDate";

export function screenshotCaption(screenshot: TScreenshot, position: number, total: number): string {
  return `${position} / ${total}   ·   ${screenshotDate(screenshot)}   ·   ${formatFileSize(screenshot.size)}`;
}
