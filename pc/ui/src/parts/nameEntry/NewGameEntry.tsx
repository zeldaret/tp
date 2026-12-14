import { ENameField, ENewGameStep } from "@/types/nameEntry";
import type { TNewGame } from "@/types/nameEntry";
import { useSaveFiles } from "@/hooks";
import { fileNameProblem } from "@/utils/saves/fileNameProblem";
import { freeFileName } from "@/utils/saves/freeFileName";
import { NameEntry } from "./NameEntry";

const fileFields: readonly ENameField[] = [ENameField.File];
const nameFields: readonly ENameField[] = [ENameField.Hero, ENameField.Horse];

export interface INewGameEntryProps {
  newGame: TNewGame;
}

export function NewGameEntry({ newGame }: INewGameEntryProps) {
  const files = useSaveFiles() ?? [];

  if (newGame.step === null) return null;

  if (newGame.step === ENewGameStep.File) {
    return (
      <NameEntry
        key={ENewGameStep.File}
        title="New Save File"
        fields={fileFields}
        defaults={{ [ENameField.File]: newGame.fileName ?? freeFileName(files) }}
        lastLabel="Next"
        problem={(_field, value) => fileNameProblem(value, files)}
        onConfirm={(names) => newGame.nameFile(names[ENameField.File])}
        onCancel={newGame.cancel}
      />
    );
  }

  return (
    <NameEntry
      key={ENewGameStep.Names}
      title="New Game"
      fields={nameFields}
      lastLabel="Start"
      onConfirm={(names) => newGame.confirm({ playerName: names[ENameField.Hero], horseName: names[ENameField.Horse] })}
      onCancel={newGame.cancel}
    />
  );
}
