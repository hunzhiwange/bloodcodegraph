export function inner() { return 5; }
export function outer() { return inner() + inner(); }
