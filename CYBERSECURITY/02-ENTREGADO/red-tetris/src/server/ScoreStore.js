import fs from 'node:fs';
import path from 'node:path';

export const MAX_HIGHSCORES = 10;

// Best scores of all rounds, kept in a JSON file (or only in memory when `file` is not given).
export default class ScoreStore {
  constructor(file = null) {
    this.file = file;
    this.scores = [];
    if (!file) return;
    try {
      const saved = JSON.parse(fs.readFileSync(file, 'utf8'));
      if (Array.isArray(saved)) this.scores = saved.slice(0, MAX_HIGHSCORES);
    } catch (err) {
      if (err.code !== 'ENOENT') console.error(`Could not read ${file}: ${err.message}`);
    }
  }

  // entries: [{ name, score, mode }]. Returns the new top list.
  add(entries) {
    const date = new Date().toISOString();
    const added = entries.filter((e) => e.score > 0).map(({ name, score, mode }) => ({ name, score, mode, date }));
    if (added.length === 0) return this.top();
    this.scores = [...this.scores, ...added].sort((a, b) => b.score - a.score).slice(0, MAX_HIGHSCORES);
    this.save();
    return this.top();
  }

  top() {
    return this.scores;
  }

  save() {
    if (!this.file) return;
    try {
      fs.mkdirSync(path.dirname(this.file), { recursive: true });
      fs.writeFileSync(this.file, JSON.stringify(this.scores, null, 2));
    } catch (err) {
      // A full disk or read-only volume must not crash the game server.
      console.error(`Could not save ${this.file}: ${err.message}`);
    }
  }
}
