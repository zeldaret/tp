import { useEffect, useState } from "react";

export function useSlideIndex(intervalMS: number): number {
  const [index, setIndex] = useState(() => Math.floor(Date.now() / intervalMS));

  useEffect(() => {
    const advance = (): void => setIndex(Math.max(index + 1, Math.floor(Date.now() / intervalMS)));
    const timer = setTimeout(advance, (index + 1) * intervalMS - Date.now());

    return () => clearTimeout(timer);
  }, [index, intervalMS]);

  return index;
}
