"use client";

import Link from "next/link";
import { useEffect, useRef, useState } from "react";
import { ChapterProgress } from "@/components/ChapterProgress";
import { Mixed } from "@/lib/bidi";
import { readProgress } from "@/lib/progress";
import { readSession, sessionFinished } from "@/lib/session-store";
import type { Lecture, Review } from "@/lib/types";

export type IndexLecture = Lecture & { practiceSummary: string };
export type IndexReview = Review & { stepIds: string[]; practiceSummary: string };

// One tab in the column: a lecture, or a review that sits right after the lecture it follows.
type Entry = { kind: "lecture"; id: string; lecture: IndexLecture } | { kind: "review"; id: string; review: IndexReview };

function interleave(lectures: IndexLecture[], reviews: IndexReview[]): Entry[] {
  return lectures.flatMap((lecture): Entry[] => [
    { kind: "lecture", id: lecture.id, lecture },
    ...reviews.filter((review) => review.after === lecture.id).map((review): Entry => ({ kind: "review", id: review.id, review })),
  ]);
}

const pad = (value: number) => String(value).padStart(2, "0");
const STEPS: Record<string, number> = { ArrowDown: 1, ArrowRight: 1, ArrowUp: -1, ArrowLeft: -1 };

// The lectures as a card file: a column of lecture tabs beside the one open lecture, so the page stays
// the same height however many lectures the course has. Every lecture is in the HTML; only the open one shows.
// It opens on the lecture in the address (#lecture-2), else the one the student last read, else lecture 1.
export function LectureIndex({ courseId, lectures, reviews = [], later }: { courseId: string; lectures: IndexLecture[]; reviews?: IndexReview[]; later: string }) {
  const entries = interleave(lectures, reviews);
  const [open, setOpen] = useState(0);
  const [live, setLive] = useState(false); // after the first switch, a newly opened lecture deals its cards in
  const [solved, setSolved] = useState<string[]>([]);
  const [last, setLast] = useState<string>();
  const [finished, setFinished] = useState<string[]>([]);
  const tabs = useRef<(HTMLButtonElement | null)[]>([]);
  const strip = useRef<HTMLDivElement>(null);

  useEffect(() => {
    const sync = () => {
      const progress = readProgress(courseId);
      setSolved(progress.solved);
      setLast(progress.last);
      setFinished(reviews.filter((review) => sessionFinished(review.stepIds, readSession(courseId, review.sessionId))).map((review) => review.id));
    };
    sync();
    window.addEventListener("study-progress", sync);
    window.addEventListener("storage", sync);
    return () => {
      window.removeEventListener("study-progress", sync);
      window.removeEventListener("storage", sync);
    };
  }, [courseId, reviews]);

  useEffect(() => {
    const atHash = () => entries.findIndex((entry) => `#${entry.id}` === location.hash);
    const reading = readProgress(courseId).last;
    const start = atHash();
    if (start >= 0) {
      setOpen(start);
      // No element carries the lecture id itself, so this is the only scroll: to the top of the list, tabs included.
      // It waits for the page to finish loading, since a smooth scroll started earlier gets cut short.
      const reveal = () => requestAnimationFrame(() => document.getElementById("deck")?.scrollIntoView({ behavior: "instant" }));
      if (document.readyState === "complete") reveal();
      else window.addEventListener("load", reveal, { once: true });
    } else {
      setOpen(Math.max(0, entries.findIndex((entry) => entry.kind === "lecture" && entry.lecture.lessons.some((lesson) => lesson.id === reading))));
    }
    const follow = () => {
      const index = atHash();
      if (index < 0) return;
      setOpen(index);
      setLive(true);
      document.getElementById("deck")?.scrollIntoView({ behavior: "smooth" });
    };
    window.addEventListener("hashchange", follow);
    return () => window.removeEventListener("hashchange", follow);
    // entries is rebuilt from these two on every render.
    // eslint-disable-next-line react-hooks/exhaustive-deps
  }, [courseId, lectures, reviews]);

  // On phones the tabs are a sideways strip: keep the open one in sight without moving the page.
  useEffect(() => {
    const row = strip.current;
    const tab = tabs.current[open];
    if (!row || !tab || row.scrollWidth <= row.clientWidth) return;
    row.scrollTo({ left: tab.offsetLeft - (row.clientWidth - tab.offsetWidth) / 2, behavior: live ? "smooth" : "auto" });
  }, [open, live]);

  const choose = (index: number) => {
    setOpen(index);
    setLive(true);
    history.replaceState(history.state, "", `#${entries[index].id}`);
  };

  const onKey = (event: React.KeyboardEvent<HTMLButtonElement>, index: number) => {
    const count = entries.length;
    // Right to left, the left arrow moves forward along the strip.
    const flip = /Left|Right/.test(event.key) && getComputedStyle(event.currentTarget).direction === "rtl" ? -1 : 1;
    const next = event.key in STEPS ? (index + STEPS[event.key] * flip + count) % count : { Home: 0, End: count - 1 }[event.key];
    if (next === undefined) return;
    event.preventDefault();
    choose(next);
    tabs.current[next]?.focus();
  };

  return (
    <div className={`deck-index${live ? " is-live" : ""}`}>
      <div className="deck-side">
        <div className="deck-tabs" role="tablist" aria-label="Lectures" aria-orientation="vertical" ref={strip}>
          {entries.map((entry, index) => {
            if (entry.kind === "review") {
              const { review } = entry;
              return (
                <button
                  key={review.id}
                  ref={(node) => { tabs.current[index] = node; }}
                  type="button"
                  role="tab"
                  id={`${review.id}-tab`}
                  className="deck-tab deck-tab-review"
                  data-done={finished.includes(review.id) || undefined}
                  aria-selected={index === open}
                  aria-controls={`${review.id}-lessons`}
                  tabIndex={index === open ? 0 : -1}
                  onClick={() => choose(index)}
                  onKeyDown={(event) => onKey(event, index)}
                >
                  {/* A checkpoint on the path between two lectures: a marker on a thin line through the number column. */}
                  <span className="deck-tab-node" aria-hidden="true"><span /></span>
                  <span className="deck-tab-text">
                    <strong>Review {review.number}</strong>
                    <span className="deck-tab-meta">
                      {coverage(review)}
                      {finished.includes(review.id) && <span className="sr-only">, Done</span>}
                    </span>
                  </span>
                </button>
              );
            }
            const { lecture } = entry;
            const ids = lecture.lessons.flatMap((lesson) => lesson.practiceIds);
            const done = ids.filter((id) => solved.includes(id)).length;
            const here = lecture.lessons.some((lesson) => lesson.id === last);
            return (
              <button
                key={lecture.id}
                ref={(node) => { tabs.current[index] = node; }}
                type="button"
                role="tab"
                id={`${lecture.id}-tab`}
                className="deck-tab"
                aria-selected={index === open}
                aria-controls={`${lecture.id}-lessons`}
                tabIndex={index === open ? 0 : -1}
                onClick={() => choose(index)}
                onKeyDown={(event) => onKey(event, index)}
              >
                <span className="deck-tab-num"><span className="sr-only">Lecture </span>{pad(lecture.number)}</span>
                <span className="deck-tab-text">
                  <strong><Mixed text={lecture.title} /></strong>
                  <span className="deck-tab-meta">
                    {lecture.lessons.length} lessons{lecture.sessionId ? " + practice" : ""}
                    {here && <span className="deck-tab-here">Your place</span>}
                  </span>
                  {done > 0 && (
                    <span className="deck-tab-bar" title={`${done} / ${ids.length} solved`}>
                      <span style={{ "--fill": done / ids.length } as React.CSSProperties} />
                    </span>
                  )}
                </span>
              </button>
            );
          })}
        </div>
        <p className="deck-soon">
          <span aria-hidden="true">+</span>
          {later}
        </p>
      </div>

      <div className="deck-panels">
        {entries.map((entry, index) => entry.kind === "review" ? (
          <div className="deck-lecture deck-review" role="tabpanel" id={`${entry.review.id}-lessons`} aria-labelledby={`${entry.review.id}-tab`} hidden={index !== open} key={entry.review.id}>
            <header className="deck-head">
              <span className="deck-badge deck-badge-review" aria-hidden="true"><span /></span>
              <div>
                <h3>Review {entry.review.number}: <Mixed text={entry.review.title} /></h3>
                <p><Mixed text={entry.review.summary} /></p>
              </div>
            </header>
            <p className="deck-step">Covers {coverage(entry.review).toLowerCase()}. Finish them first, then check that it all stuck.</p>
            <Link className="deck-practice" href={`/sessions/${entry.review.sessionId}/`}>
              <strong>Review {entry.review.number}{finished.includes(entry.review.id) ? " · done" : ""}</strong>
              <span>{entry.review.practiceSummary}</span>
              <span className="deck-practice-go">Start review <span aria-hidden="true">→</span></span>
            </Link>
          </div>
        ) : (
          <LecturePanel key={entry.id} courseId={courseId} lecture={entry.lecture} hidden={index !== open} />
        ))}
      </div>
    </div>
  );

  function coverage(review: IndexReview) {
    const numbers = lectures.filter((lecture) => review.covers.includes(lecture.id)).map((lecture) => lecture.number);
    return numbers.length === 1 ? `Lecture ${numbers[0]}` : `Lectures ${numbers[0]}–${numbers[numbers.length - 1]}`;
  }
}

function LecturePanel({ courseId, lecture, hidden }: { courseId: string; lecture: IndexLecture; hidden: boolean }) {
  return (
          <div className="deck-lecture" role="tabpanel" id={`${lecture.id}-lessons`} aria-labelledby={`${lecture.id}-tab`} hidden={hidden}>
            <header className="deck-head">
              <span className="deck-badge" aria-hidden="true">{pad(lecture.number)}</span>
              <div>
                <h3>Lecture {lecture.number}: <Mixed text={lecture.title} /></h3>
                <p><Mixed text={lecture.summary} /></p>
                <ChapterProgress courseId={courseId} practiceIds={lecture.lessons.flatMap((lesson) => lesson.practiceIds)} />
              </div>
            </header>
            {lecture.sessionId && (
              <p className="deck-step">
                <span aria-hidden="true">1</span> First, read the lessons in order
              </p>
            )}
            <ol className="deck-grid">
              {lecture.lessons.map((lesson, lessonIndex) => (
                <li key={lesson.id} style={{ "--i": lessonIndex } as React.CSSProperties}>
                  <Link href={`/topics/${lesson.id}`}>
                    <span className="deck-num">{pad(lesson.lessonNumber)}</span>
                    <strong data-vt-title><Mixed text={lesson.title} /></strong>
                    {lesson.blurb && <span className="deck-blurb"><Mixed text={lesson.blurb} /></span>}
                    <ChapterProgress courseId={courseId} practiceIds={lesson.practiceIds} />
                  </Link>
                </li>
              ))}
            </ol>
            {lecture.sessionId && (
              <>
                <p className="deck-step">
                  <span aria-hidden="true">2</span> Then, do the practice
                </p>
                <Link className="deck-practice" href={`/sessions/${lecture.sessionId}/`}>
                  <strong>Lecture {lecture.number} practice</strong>
                  <span>{lecture.practiceSummary}</span>
                  <span className="deck-practice-go">Start practice <span aria-hidden="true">→</span></span>
                </Link>
              </>
            )}
          </div>
  );
}
