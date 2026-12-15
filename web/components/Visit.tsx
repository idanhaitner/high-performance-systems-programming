"use client";

import { useEffect } from "react";
import { readProgress, writeProgress } from "@/lib/progress";

export function Visit({ courseId, slug }: { courseId: string; slug: string }) {
  useEffect(() => {
    const progress = readProgress(courseId);
    const read = progress.read ?? [];
    if (progress.last !== slug || !read.includes(slug))
      writeProgress(courseId, { ...progress, last: slug, read: read.includes(slug) ? read : [...read, slug] });
  }, [courseId, slug]);
  return null;
}
