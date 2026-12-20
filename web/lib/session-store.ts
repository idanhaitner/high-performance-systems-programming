import { storageKey } from "./progress";

export type SessionState = { step: number; done: string[]; skipped: string[] };

const empty = (): SessionState => ({ step: 0, done: [], skipped: [] });

// Exercises replaced on 2026-12-01 keep the done/skipped marks students saved under the old id.
export const RENAMED_STEPS: Record<string, string> = {
  "ex-hoist-strlen": "ex-normalize",
  "ex-branchless-update": "ex-clamp-pixels",
  "ex-bump-alloc": "ex-arena-align",
  "ex-ordered-transfer": "ex-move-stock",
  "ex-four-sums": "ex-four-maxes",
  "ex-thread-squares": "ex-word-vowels",
  "ex-parallel-sum": "ex-parallel-dot",
  "ex-split-points": "ex-pixel-planes",
  "ex-reorder-fields": "ex-packet-header",
};

const strings = (value: unknown): string[] =>
  Array.isArray(value)
    ? value.filter((item): item is string => typeof item === "string").map((id) => RENAMED_STEPS[id] ?? id)
    : [];

function get(key: string): string | null {
  try {
    return localStorage.getItem(key);
  } catch {
    return null;
  }
}

function set(key: string, value: string) {
  try {
    localStorage.setItem(key, value);
  } catch {
    // Storage can be blocked or full; progress just won't be saved.
  }
}

export function readSession(courseId: string, sessionId: string): SessionState {
  const raw = get(`${storageKey(courseId)}:session:${sessionId}`);
  if (!raw) return empty();
  try {
    const parsed = JSON.parse(raw) as Partial<SessionState> | null;
    if (!parsed || typeof parsed !== "object") return empty();
    const step = typeof parsed.step === "number" && Number.isFinite(parsed.step) ? parsed.step : 0;
    return { step, done: strings(parsed.done), skipped: strings(parsed.skipped) };
  } catch {
    return empty();
  }
}

// Where to reopen: the first step not yet done or skipped. Stored step numbers go
// stale when a session's content changes, but step ids stay true. Past the last
// step means every step has been handled.
export function resumeStep(stepIds: string[], state: SessionState): number {
  const open = stepIds.findIndex((id) => !state.done.includes(id) && !state.skipped.includes(id));
  return open === -1 ? stepIds.length : open;
}

// A session is finished once the student got through it: every step done or skipped.
export function sessionFinished(stepIds: string[], state: SessionState): boolean {
  return resumeStep(stepIds, state) === stepIds.length;
}

export function writeSession(courseId: string, sessionId: string, state: SessionState) {
  set(`${storageKey(courseId)}:session:${sessionId}`, JSON.stringify(state));
  window.dispatchEvent(new Event("study-progress"));
}

export function readCode(courseId: string, exerciseId: string): string | null {
  return get(`${storageKey(courseId)}:code:${exerciseId}`);
}

export function writeCode(courseId: string, exerciseId: string, code: string) {
  set(`${storageKey(courseId)}:code:${exerciseId}`, code);
}

export function readSplit(courseId: string, name: string): string | null {
  return get(`${storageKey(courseId)}:split:${name}`);
}

export function writeSplit(courseId: string, name: string, fraction: number) {
  set(`${storageKey(courseId)}:split:${name}`, String(fraction));
}

export function readLabPage(courseId: string, labId: string): number {
  const page = Number(get(`${storageKey(courseId)}:lab-page:${labId}`));
  return Number.isInteger(page) && page >= 0 ? page : 0;
}

export function writeLabPage(courseId: string, labId: string, page: number) {
  set(`${storageKey(courseId)}:lab-page:${labId}`, String(page));
}

export function clearCode(courseId: string, exerciseId: string) {
  try {
    localStorage.removeItem(`${storageKey(courseId)}:code:${exerciseId}`);
  } catch {
    // ignore
  }
}


// What the student chose in a question, so it is still there when they come back.
export type CheckAnswer = { picked: number | null; many: number[]; values: string[]; graded: boolean };

const ints = (value: unknown): number[] =>
  Array.isArray(value) ? value.filter((item): item is number => Number.isInteger(item) && item >= 0) : [];

export function readAnswer(courseId: string, checkId: string): CheckAnswer | null {
  const raw = get(`${storageKey(courseId)}:check:${checkId}`);
  if (!raw) return null;
  try {
    const parsed = JSON.parse(raw) as Partial<CheckAnswer> | null;
    if (!parsed || typeof parsed !== "object") return null;
    return {
      picked: Number.isInteger(parsed.picked) && (parsed.picked as number) >= 0 ? (parsed.picked as number) : null,
      many: ints(parsed.many),
      values: Array.isArray(parsed.values) ? parsed.values.map((item) => (typeof item === "string" ? item : "")) : [],
      graded: parsed.graded === true,
    };
  } catch {
    return null;
  }
}

export function writeAnswer(courseId: string, checkId: string, answer: CheckAnswer) {
  set(`${storageKey(courseId)}:check:${checkId}`, JSON.stringify(answer));
}
