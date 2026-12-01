// @vitest-environment jsdom
import { act, createElement } from "react";
import { createRoot, type Root } from "react-dom/client";
import { afterEach, beforeEach, describe, expect, it, vi } from "vitest";
import { type IndexLecture, type IndexReview, LectureIndex } from "@/components/landing/LectureIndex";
import { writeProgress } from "./progress";
import { writeSession } from "./session-store";

(globalThis as { IS_REACT_ACT_ENVIRONMENT?: boolean }).IS_REACT_ACT_ENVIRONMENT = true;

let host: HTMLElement;
let root: Root;

beforeEach(() => {
  localStorage.clear();
  history.replaceState(null, "", "/");
  vi.stubGlobal("matchMedia", () => ({ matches: false, addEventListener() {}, removeEventListener() {} }));
  host = document.body.appendChild(document.createElement("div"));
  root = createRoot(host);
});

afterEach(() => {
  act(() => root.unmount());
  host.remove();
  vi.unstubAllGlobals();
});

const lecture = (n: number): IndexLecture => ({
  id: `lecture-${n}`,
  number: n,
  title: `Lecture title ${n}`,
  summary: "Summary.",
  lessons: [{ id: `topic-${n}`, title: `Topic ${n}`, blurb: "", lessonNumber: 1, practiceIds: [] }],
  sessionId: null,
  practiceSummary: "",
});

const review: IndexReview = {
  id: "review-1",
  number: 1,
  title: "Review title",
  summary: "Mixed questions.",
  after: "lecture-2",
  covers: ["lecture-1", "lecture-2"],
  sessionId: "review-1",
  stepIds: ["a", "b"],
  practiceSummary: "2 quick questions",
};

function render() {
  act(() => {
    root.render(createElement(LectureIndex, { courseId: "c", lectures: [lecture(1), lecture(2), lecture(3)], reviews: [review], later: "More soon" }));
  });
}

const tabIds = () => [...host.querySelectorAll('[role="tab"]')].map((tab) => tab.id);
const openPanel = () => [...host.querySelectorAll<HTMLElement>('[role="tabpanel"]')].find((panel) => !panel.hidden)?.id;
const press = (id: string, key: string) =>
  act(() => {
    host.querySelector(`#${id}`)!.dispatchEvent(new KeyboardEvent("keydown", { key, bubbles: true }));
  });

describe("LectureIndex with reviews", () => {
  it("puts the review tab right after the lecture it follows", () => {
    render();
    expect(tabIds()).toEqual(["lecture-1-tab", "lecture-2-tab", "review-1-tab", "lecture-3-tab"]);
  });

  it("opens the lecture in the address, not the review before it", () => {
    history.replaceState(null, "", "/#lecture-3");
    render();
    expect(openPanel()).toBe("lecture-3-lessons");
  });

  it("opens the review in the address", () => {
    history.replaceState(null, "", "/#review-1");
    render();
    expect(openPanel()).toBe("review-1-lessons");
  });

  it("opens the lecture the student last read", () => {
    writeProgress("c", { solved: [], last: "topic-3" });
    render();
    expect(openPanel()).toBe("lecture-3-lessons");
  });

  it("moves through lecture and review tabs with the keys", () => {
    render();
    press("lecture-2-tab", "ArrowDown");
    expect(document.activeElement?.id).toBe("review-1-tab");
    press("review-1-tab", "End");
    expect(document.activeElement?.id).toBe("lecture-3-tab");
  });

  it("links the review panel to the review session", () => {
    history.replaceState(null, "", "/#review-1");
    render();
    const link = host.querySelector<HTMLAnchorElement>("#review-1-lessons a.deck-practice");
    expect(link?.getAttribute("href")).toMatch(/^\/sessions\/review-1\/?$/);
    expect(link?.textContent).toContain("Start review");
  });

  it("marks the review done only once every step is done or skipped", () => {
    writeSession("c", "review-1", { step: 1, done: ["a"], skipped: [] });
    render();
    expect(host.querySelector("#review-1-tab")?.textContent).not.toContain("Done");
    writeSession("c", "review-1", { step: 2, done: ["a"], skipped: ["b"] });
    act(() => {
      window.dispatchEvent(new Event("study-progress"));
    });
    expect(host.querySelector("#review-1-tab")?.textContent).toContain("Done");
  });
});
