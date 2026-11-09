/** DESIGN CONTRACT ONLY. Host/message bridge is not implemented. */
export type Result = 0 | -1 | -2 | -3 | -4 | -5 | -6 | -7;
export type Action = "left" | "right" | "up" | "down" | "primary" | "secondary" | "pause";
export type PetAction = "idle" | "happy" | "sad" | "jump";
export type PauseReason = "user" | "dialogue" | "disconnect" | "overload" | "power" | "background";
export type Json = null | boolean | number | string | Json[] | { [key: string]: Json };
export interface Rect { x: number; y: number; w: number; h: number }
export interface Input {
  held: readonly Action[];
  moveX: number; moveY: number; // integer Q15 [-32767,32767]
  pointer: { x: number; y: number; down: boolean };
  acceleration: { valid: boolean; xMg: number; yMg: number; zMg: number };
}
export type Event =
  | { kind: "action"; tMs: number; action: Action; down: boolean }
  | { kind: "pointer_down" | "pointer_move" | "pointer_up"; tMs: number; x: number; y: number }
  | { kind: "pointer_cancel" | "input_cancel"; tMs: number }
  | { kind: "save_result"; tMs: number; requestToken: number; result: Result };
/** Functions accept bounded requests. Successful acceptance is not completion. */
export interface Host {
  capability(id: string): boolean;
  petReact(action: PetAction): Result;
  sound(assetId: number): Result;
  requestSave(requestToken: number): Result;
  requestExit(): Result;
}
/** Same bounded command semantics as native pa_canvas; no DOM/Node handles. */
export interface Canvas {
  clear(rgb: number): Result;
  rect(rect: Rect, rgb: number): Result;
  sprite(assetId: number, destination: Rect): Result;
  text(x: number, y: number, utf8: string, rgb: number): Result;
  pet(destination: Rect): Result;
}
export interface Start { width: number; height: number; tickMs: number; seed: number }
export interface Game {
  id: string;
  init(host: Host, start: Start): Result;
  event(event: Event): Result;
  update(input: Input, dtMs: number): Result;
  render(canvas: Canvas): Result;
  stop(): void;
  pause?(reason: PauseReason, paused: boolean): Result;
  /** Both or neither; serialize to a <=4096 byte UTF-8 JSON object. */
  checkpoint?(): { [key: string]: Json };
  restore?(payload: { [key: string]: Json }, sourceSaveVersion: number): Result;
}
/** Proposed template export. Only one game instance per isolated context. */
export type CreateGame = () => Game;
