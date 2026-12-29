import { ESetupError } from "@/types/setup";

const help: Readonly<Record<ESetupError, string>> = {
  [ESetupError.NotDisc]: "That file is not a Twilight Princess disc image. Pick a dump of your own disc.",
  [ESetupError.WrongDisc]: "This image is a different game. Pick a Twilight Princess disc image.",
  [ESetupError.WiiDisc]: "Wii discs are not supported yet. Pick a GameCube disc image.",
  [ESetupError.Format]: "This disc image format is not supported. Convert it to ISO or RVZ first.",
  [ESetupError.Read]: "The disc image could not be read. Check that the drive is connected and has free space.",
  [ESetupError.Corrupt]: "The disc image is damaged. Dump the disc again or verify its checksum.",
  [ESetupError.Convert]: "The files were extracted but could not be converted. Try again.",
  [ESetupError.Busy]: "Another program is using the game data folder. Close programs and Explorer windows that have it open, then try again.",
  [ESetupError.NotGameFolder]:
    "That folder cannot be used. Pick an extracted Twilight Princess disc with the folders files and sys inside.",
};

export function setupErrorHelp(error: ESetupError | null): string {
  return error ? help[error] : "Something stopped the extraction. Try again, or pick a different disc image.";
}
