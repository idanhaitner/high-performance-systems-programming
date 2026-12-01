// @vitest-environment jsdom
import { act, createElement } from "react";
import { createRoot, type Root } from "react-dom/client";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";
import { Stepper } from "@/components/session/Stepper";
import { writeSession } from "./session-store";
import type { Session } from "./types";

(globalThis as { IS_REACT_ACT_ENVIRONMENT?: boolean }).IS_REACT_ACT_ENVIRONMENT = true;

let host: HTMLElement;
let root: Root;

beforeEach(() => {
  localStorage.clear();
  vi.stubGlobal("matchMedia", () => ({ matches: false, addEventListener() {}, removeEventListener() {} }));
  host = document.body.appendChild(document.createElement("div"));
  root = createRoot(host);
});

afterEach(() => {
  act(() => root.unmount());
  host.remove();
  vi.unstubAllGlobals();
});

const session: Session = {
  id: "s1",
  lectureId: "",
  title: "A session",
  steps: [
    { kind: "check", id: "one", block: { type: "directive", name: "check", attrs: { id: "one" }, children: [] } },
    { kind: "check", id: "two", block: { type: "directive", name: "check", attrs: { id: "two" }, children: [] } },
  ],
};
const lesson = { id: "topic-one", title: "Topic one" };
const rendered = { one: { lesson, content: "Q1" }, two: { lesson, content: "Q2" } };
const answer = (id: string, correct: boolean) =>
  act(() => {
    window.dispatchEvent(new CustomEvent("study-check", { detail: { id, correct } }));
  });

function render(reviewNumber: number | null) {
  act(() => {
    root.render(createElement(Stepper, { session, courseId: "c", harness: "", rendered, lectureNumber: null, reviewNumber, intro: null }));
  });
}

const reread = () => host.querySelector(".workspace-lesson");

describe("Stepper reread link", () => {
  it("shows at once in a lecture practice", () => {
    render(null);
    expect(reread()?.textContent).toContain("Topic one");
  });

  it("stays hidden in a review until the step is done", () => {
    render(1);
    expect(reread()).toBeNull();
  });

  it("shows in a review once the step is done", () => {
    writeSession("c", "s1", { step: 0, done: [], skipped: [] });
    render(1);
    expect(reread()).toBeNull();
    act(() => root.unmount());
    root = createRoot(host);
    writeSession("c", "s1", { step: 1, done: ["one", "two"], skipped: [] });
    // Every step done: the stepper reopens past the end, so go back to step 2.
    render(1);
    const back = [...host.querySelectorAll("button")].find((b) => /back/i.test(b.textContent ?? "") || b.getAttribute("aria-label")?.match(/back/i));
    act(() => back?.click());
    expect(reread()?.textContent).toContain("Topic one");
  });

  it("shows in a review after a wrong answer", () => {
    render(1);
    answer("one", false);
    expect(reread()?.textContent).toContain("Topic one");
  });

  it("names the review when it is finished", () => {
    writeSession("c", "s1", { step: 2, done: ["one"], skipped: ["two"] });
    render(2);
    expect(host.textContent).toContain("Review 2 finished");
  });
});
