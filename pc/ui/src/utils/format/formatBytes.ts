const megabyte = 1024 * 1024;

export function formatBytes(bytes: number): string {
  return `${(bytes / megabyte).toFixed(1)} MB`;
}
