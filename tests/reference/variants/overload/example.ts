export function outer(value: number): number;
export function outer(value: string): string;
export function outer(value: number | string) { return value; }
