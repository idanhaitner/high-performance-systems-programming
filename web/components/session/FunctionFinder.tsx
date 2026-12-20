"use client";

import { useEffect, useMemo, useRef, useState } from "react";
import { findFunctions, sourceLabel, SUGGESTIONS, type CFunction } from "@/lib/c-reference";

// A magnifying glass with a small "f" in it: look up a function.
function FinderMark() {
  return (
    <svg className="finder-mark" viewBox="0 0 24 24" aria-hidden="true">
      <circle cx="10.5" cy="10.5" r="6.75" fill="none" strokeWidth="2" />
      <path d="M15.6 15.6 20.5 20.5" fill="none" strokeWidth="2.6" strokeLinecap="round" />
      <path d="M12.2 7.6h-.4c-.8 0-1.3.5-1.3 1.3v5.2M9 10.6h3.4" fill="none" strokeWidth="1.6" strokeLinecap="round" />
    </svg>
  );
}

function Card({ entry }: { entry: CFunction }) {
  const [copied, setCopied] = useState(false);
  const copy = async () => {
    try {
      await navigator.clipboard.writeText(entry.example);
      setCopied(true);
      setTimeout(() => setCopied(false), 1400);
    } catch {
      // Clipboard access can be refused; the example stays on screen to select by hand.
    }
  };
  return (
    <article className="finder-card">
      <div className="finder-card-head">
        <code className="finder-name">{entry.name}</code>
        <span className="finder-header">{sourceLabel(entry.header)}</span>
      </div>
      <p>{entry.does}</p>
      <code className="finder-signature">{entry.signature}</code>
      <div className="finder-example">
        <pre><code>{entry.example}</code></pre>
        <button type="button" className="finder-copy" onClick={copy} aria-label={`Copy the example for ${entry.name}`}>{copied ? "Copied" : "Copy"}</button>
      </div>
    </article>
  );
}

// A floating button over the code that opens a small finder: say what you need, get the C function or syntax for it.
export function FunctionFinder() {
  const [open, setOpen] = useState(false);
  const [query, setQuery] = useState("");
  const button = useRef<HTMLButtonElement>(null);
  const panel = useRef<HTMLDivElement>(null);
  const input = useRef<HTMLInputElement>(null);
  const results = useMemo(() => findFunctions(query), [query]);

  useEffect(() => {
    if (!open) return;
    input.current?.focus();
    // A click anywhere else puts it away, like any popover.
    const away = (event: PointerEvent) => {
      const target = event.target as Node;
      if (!panel.current?.contains(target) && !button.current?.contains(target)) setOpen(false);
    };
    document.addEventListener("pointerdown", away);
    return () => document.removeEventListener("pointerdown", away);
  }, [open]);

  const close = () => {
    setOpen(false);
    button.current?.focus();
  };

  return (
    <div className="finder">
      {open && (
        <div
          ref={panel}
          className="finder-panel"
          role="dialog"
          aria-label="Find C, OpenMP, or CUDA syntax"
          onKeyDown={(event) => {
            if (event.key !== "Escape") return;
            event.stopPropagation();
            close();
          }}
        >
          <div className="finder-head">
            <span className="finder-badge"><FinderMark /></span>
            <div>
              <p className="finder-title">Syntax finder</p>
              <p className="finder-sub">C, threads, OpenMP, and CUDA. Say what you need to do, or type a name.</p>
            </div>
            <button type="button" className="finder-close" onClick={close} aria-label="Close the syntax finder">
              <svg viewBox="0 0 24 24" aria-hidden="true"><path d="m6 6 12 12M18 6 6 18" fill="none" strokeWidth="2" strokeLinecap="round" /></svg>
            </button>
          </div>
          <input
            ref={input}
            className="finder-input"
            type="search"
            placeholder="copy a string, parallel for, cudaMemcpy…"
            aria-label="What do you need to do?"
            value={query}
            onChange={(event) => setQuery(event.target.value)}
            autoComplete="off"
            spellCheck={false}
          />
          <div className="finder-body" aria-live="polite">
            {query.trim() === "" ? (
              <div className="finder-chips">
                <p>Try</p>
                {SUGGESTIONS.map((suggestion) => (
                  <button key={suggestion} type="button" onClick={() => { setQuery(suggestion); input.current?.focus(); }}>{suggestion}</button>
                ))}
              </div>
            ) : results.length === 0 ? (
              <p className="finder-empty">Nothing here for &ldquo;{query}&rdquo;. Try a plainer word, like copy, lock, loop, or print.</p>
            ) : (
              <ol className="finder-results">
                {results.map((entry) => <li key={entry.name}><Card entry={entry} /></li>)}
              </ol>
            )}
          </div>
          <p className="finder-foot">A built-in reference. It runs in this page and sends nothing anywhere.</p>
        </div>
      )}
      <button
        ref={button}
        type="button"
        className="finder-button"
        aria-expanded={open}
        aria-label={open ? "Close the syntax finder" : "Find C, OpenMP, or CUDA syntax"}
        title="Find C, OpenMP, or CUDA syntax"
        onClick={() => (open ? close() : setOpen(true))}
      >
        <FinderMark />
      </button>
    </div>
  );
}
