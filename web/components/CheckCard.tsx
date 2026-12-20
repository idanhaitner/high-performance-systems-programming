"use client";

import { useContext, useEffect, useRef, useState } from "react";
import { Inline } from "@/lib/inline";
import { readAnswer, writeAnswer } from "@/lib/session-store";
import type { Block } from "@/lib/types";
import { CheckFrameContext } from "./session/check-frame";

type Choice = { correct: boolean; text: React.ReactNode };
type Blank = { correct: string; options: string[] };

const BLANK = /\{\{=([^{}]+)\}\}/g;

function hash(text: string) {
  let value = 2166136261;
  for (let index = 0; index < text.length; index += 1) {
    value ^= text.charCodeAt(index);
    value = Math.imul(value, 16777619);
  }
  return value >>> 0;
}

function shuffle<T>(items: T[], seed: number) {
  const copy = [...items];
  let state = seed || 1;
  for (let index = copy.length - 1; index > 0; index -= 1) {
    state = (Math.imul(state, 1664525) + 1013904223) >>> 0;
    const swap = state % (index + 1);
    const held = copy[index];
    copy[index] = copy[swap];
    copy[swap] = held;
  }
  return copy;
}

function Mark({ right }: { right: boolean }) {
  return right ? (
    <svg className="choice-mark" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2.5" strokeLinecap="round" strokeLinejoin="round" aria-hidden="true">
      <circle cx="12" cy="12" r="9.5" />
      <path d="m7.5 12.5 3 3 6-6.5" />
    </svg>
  ) : (
    <svg className="choice-mark" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2.5" strokeLinecap="round" strokeLinejoin="round" aria-hidden="true">
      <path d="M12 3 21.5 20h-19z" />
      <path d="m9.5 11.5 5 5m0-5-5 5" />
    </svg>
  );
}

// restored: the answer was brought back from storage, not just checked, so nothing should celebrate it.
export function reportCheck(id: string, correct: boolean, restored = false) {
  window.dispatchEvent(new CustomEvent("study-check", { detail: { id, correct, restored } }));
}

function blanksIn(blocks: Block[]): Blank[] {
  const found: Blank[] = [];
  const take = (text: string) => {
    for (const match of text.matchAll(BLANK)) {
      const options = match[1].split("|").map((option) => option.trim()).filter(Boolean);
      if (options.length >= 2) found.push({ correct: options[0], options });
    }
  };
  const walk = (items: Block[]) => {
    for (const block of items) {
      if (block.type === "paragraph" || block.type === "quote" || block.type === "code" || block.type === "heading" || block.type === "math") {
        take(block.text);
      } else if (block.type === "list") {
        for (const item of block.items) {
          take(item.text);
          walk(item.children);
        }
      } else if (block.type === "directive") {
        walk(block.children);
      }
    }
  };
  walk(blocks);
  return found;
}

function BlankSelect({
  index,
  options,
  value,
  onChange,
}: {
  index: number;
  options: string[];
  value: string;
  onChange: (index: number, value: string) => void;
}) {
  return (
    <select
      className="blank-select"
      aria-label={`Blank ${index + 1}`}
      value={value}
      onChange={(event) => onChange(index, event.target.value)}
    >
      <option value="">Choose</option>
      {options.map((option, optionIndex) => (
        <option key={`${optionIndex}-${option}`} value={option}>
          {option}
        </option>
      ))}
    </select>
  );
}

function fill(
  text: string,
  start: number,
  prose: boolean,
  menus: string[][],
  values: string[],
  onChange: (index: number, value: string) => void,
) {
  const nodes: React.ReactNode[] = [];
  const pattern = /\{\{=([^{}]+)\}\}/g;
  let last = 0;
  let cursor = start;
  let part = 0;
  let match: RegExpExecArray | null;
  while ((match = pattern.exec(text))) {
    if (match.index > last) {
      const slice = text.slice(last, match.index);
      nodes.push(prose ? <Inline key={`t-${start}-${part}`} text={slice} /> : <span key={`t-${start}-${part}`}>{slice}</span>);
      part += 1;
    }
    nodes.push(
      <BlankSelect
        key={`b-${cursor}`}
        index={cursor}
        options={menus[cursor] ?? []}
        value={values[cursor] ?? ""}
        onChange={onChange}
      />,
    );
    cursor += 1;
    last = match.index + match[0].length;
    part += 1;
  }
  if (last < text.length) {
    const slice = text.slice(last);
    nodes.push(prose ? <Inline key={`t-${start}-end`} text={slice} /> : <span key={`t-${start}-end`}>{slice}</span>);
  }
  return { nodes, next: cursor };
}

function PromptBlocks({
  blocks,
  menus,
  values,
  onChange,
}: {
  blocks: Block[];
  menus: string[][];
  values: string[];
  onChange: (index: number, value: string) => void;
}) {
  const cursor = { n: 0 };
  return <>{renderPrompt(blocks, cursor, menus, values, onChange)}</>;
}

function renderPrompt(
  blocks: Block[],
  cursor: { n: number },
  menus: string[][],
  values: string[],
  onChange: (index: number, value: string) => void,
): React.ReactNode[] {
  return blocks.map((block, index) => {
    const key = `${block.type}-${index}`;
    if (block.type === "paragraph" || block.type === "quote" || block.type === "heading" || block.type === "math") {
      const text = block.type === "math" ? `$${block.text}$` : block.text;
      const filled = fill(text, cursor.n, true, menus, values, onChange);
      cursor.n = filled.next;
      if (block.type === "quote") return <blockquote key={key}>{filled.nodes}</blockquote>;
      if (block.type === "heading") return <p key={key}><strong>{filled.nodes}</strong></p>;
      return <p key={key}>{filled.nodes}</p>;
    }
    if (block.type === "code") {
      const filled = fill(block.text, cursor.n, false, menus, values, onChange);
      cursor.n = filled.next;
      return (
        <div className="code-panel" data-lang={block.lang || "text"} key={key}>
          <span className="lang">{block.lang || "text"}</span>
          <div className="code-scroll">
            <pre className="blank-pre">
              <code>{filled.nodes}</code>
            </pre>
          </div>
        </div>
      );
    }
    if (block.type === "list") {
      const Tag = block.ordered ? "ol" : "ul";
      return (
        <Tag key={key}>
          {block.items.map((item, itemIndex) => {
            const filled = fill(item.text, cursor.n, true, menus, values, onChange);
            cursor.n = filled.next;
            return (
              <li key={itemIndex}>
                {filled.nodes}
                {item.children.length > 0 && renderPrompt(item.children, cursor, menus, values, onChange)}
              </li>
            );
          })}
        </Tag>
      );
    }
    return null;
  });
}

export function CheckCard({
  id,
  question,
  choices,
  why,
  prompt,
  inText,
  textOnly = false,
  courseId = "",
}: {
  id: string;
  question: React.ReactNode;
  choices: Choice[];
  why: React.ReactNode;
  prompt?: Block[];
  inText?: boolean;
  textOnly?: boolean;
  courseId?: string;
}) {
  const frame = useContext(CheckFrameContext);
  const blanks = prompt ? blanksIn(prompt) : [];
  const blankMode = blanks.length > 0;
  const multi = !blankMode && choices.filter((choice) => choice.correct).length > 1;
  const [picked, setPicked] = useState<number | null>(null);
  const [pickedMany, setPickedMany] = useState<number[]>([]);
  const [values, setValues] = useState<string[]>([]);
  const [menus] = useState(() =>
    blanks.map((blank, index) => shuffle(blank.options, hash(`${id}:${index}:${blank.correct}`))),
  );
  const [graded, setGraded] = useState(false);
  const [loaded, setLoaded] = useState(false);
  const restored = useRef(false);

  // Read after mounting, so the page the server sent and the first render in the browser match.
  useEffect(() => {
    const saved = readAnswer(courseId, id);
    if (saved) {
      setPicked(saved.picked != null && saved.picked < choices.length ? saved.picked : null);
      setPickedMany(saved.many.filter((index) => index < choices.length));
      setValues(saved.values.slice(0, blanks.length));
      setGraded(saved.graded);
      restored.current = saved.graded;
    }
    setLoaded(true);
    // Only on mount: later changes come from the student and are saved below.
  }, [courseId, id]);

  useEffect(() => {
    if (loaded) writeAnswer(courseId, id, { picked, many: pickedMany, values, graded });
  }, [loaded, courseId, id, picked, pickedMany, values, graded]);

  const manyCorrect =
    multi &&
    choices.length > 0 &&
    choices.every((choice, index) => choice.correct === pickedMany.includes(index));
  const oneCorrect = !multi && !blankMode && picked != null && Boolean(choices[picked]?.correct);
  const blanksReady = blankMode && values.length === blanks.length && values.every((value) => value !== "");
  const blanksCorrect = blanksReady && blanks.every((blank, index) => values[index] === blank.correct);
  const hasAnswer = blankMode ? blanksReady : multi ? pickedMany.length > 0 : picked != null;
  const correct = blankMode ? blanksCorrect : multi ? manyCorrect : oneCorrect;

  useEffect(() => {
    if (!graded) return;
    reportCheck(id, hasAnswer && correct, restored.current);
    restored.current = false;
  }, [graded, hasAnswer, correct, id]);

  function changeBlank(index: number, value: string) {
    setValues((current) => {
      const next = blanks.map((_, blankIndex) => current[blankIndex] ?? "");
      next[index] = value;
      return next;
    });
    setGraded(false);
    reportCheck(id, false);
  }

  const statement = (
    <div className="statement">
      {blankMode && prompt ? (
        <PromptBlocks blocks={prompt} menus={menus} values={values} onChange={changeBlank} />
      ) : (
        question
      )}
    </div>
  );
  const options = (
    <>
      {multi && <p className="check-note">Select every answer that applies.</p>}
      {!blankMode && (
        <div className="choices">
          {choices.map((choice, index) => {
            const on = multi ? pickedMany.includes(index) : picked === index;
            const marked = graded && on;
            const state = marked ? (choice.correct ? " is-right" : " is-wrong") : "";
            return (
              <label key={index} className={`${on ? "is-picked" : ""}${state}`}>
                <input
                  type={multi ? "checkbox" : "radio"}
                  name={id}
                  checked={on}
                  onChange={() => {
                    if (multi) {
                      setPickedMany((current) =>
                        current.includes(index) ? current.filter((item) => item !== index) : [...current, index],
                      );
                    } else {
                      setPicked(index);
                    }
                    setGraded(false);
                    reportCheck(id, false);
                  }}
                />
                <span>{choice.text}</span>
                {marked && <Mark right={choice.correct} />}
                {marked && <span className="sr-only">{choice.correct ? "(right)" : "(wrong)"}</span>}
              </label>
            );
          })}
        </div>
      )}
    </>
  );
  const results = (
    <>
      {graded && !hasAnswer && <p className="check-result">Choose an answer first.</p>}
      {graded && hasAnswer && correct && <p className="check-result is-yes"><Mark right />Yes. That is the answer.</p>}
      {graded && hasAnswer && !correct && <p className="check-result is-no"><Mark right={false} />That is not it. The reason is below.</p>}
      {graded && hasAnswer && <div className="check-why">{why}</div>}
    </>
  );

  return (
    <form
      className="card check"
      id={id}
      data-in-text={inText ? "" : undefined}
      onSubmit={(event) => {
        event.preventDefault();
        setGraded(true);
      }}
    >
      {frame ? (
        frame({
          question: statement,
          answers: (
            <>
              {blankMode && !graded && <p className="results-empty">Choose an answer in each blank, then press Check.</p>}
              {options}
            </>
          ),
          results,
          right: graded && hasAnswer && correct,
          textOnly,
        })
      ) : (
        <>
          {statement}
          {options}
          <div className="actions">
            <button type="submit">Check</button>
          </div>
          {results}
        </>
      )}
    </form>
  );
}
