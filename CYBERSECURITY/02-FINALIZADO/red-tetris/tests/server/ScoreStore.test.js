import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { afterEach, describe, expect, it, vi } from 'vitest';
import ScoreStore, { MAX_HIGHSCORES } from '../../src/server/ScoreStore.js';

const dirs = [];
const tmpFile = () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'red-tetris-'));
  dirs.push(dir);
  return path.join(dir, 'sub', 'scores.json');
};

afterEach(() => {
  dirs.splice(0).forEach((d) => fs.rmSync(d, { recursive: true, force: true }));
  vi.restoreAllMocks();
});

describe('ScoreStore', () => {
  it('keeps the best scores sorted and ignores zero', () => {
    const store = new ScoreStore();
    store.add([{ name: 'a', score: 100, mode: 'classic' }, { name: 'b', score: 0, mode: 'classic' }]);
    const top = store.add([{ name: 'c', score: 300, mode: 'fast' }]);
    expect(top.map((s) => s.name)).toEqual(['c', 'a']);
    expect(top[0]).toMatchObject({ score: 300, mode: 'fast' });
    expect(store.add([{ name: 'z', score: 0 }])).toBe(store.top());
    const many = Array.from({ length: 20 }, (_, i) => ({ name: `p${i}`, score: i + 1, mode: 'classic' }));
    expect(store.add(many)).toHaveLength(MAX_HIGHSCORES);
  });

  it('persists scores to a file and loads them back', () => {
    const file = tmpFile();
    expect(new ScoreStore(file).top()).toEqual([]); // missing file is fine
    new ScoreStore(file).add([{ name: 'alice', score: 40, mode: 'classic' }]);
    expect(new ScoreStore(file).top()).toMatchObject([{ name: 'alice', score: 40 }]);
  });

  it('survives a corrupt or unwritable file', () => {
    const error = vi.spyOn(console, 'error').mockImplementation(() => {});
    const file = tmpFile();
    fs.mkdirSync(path.dirname(file), { recursive: true });
    fs.writeFileSync(file, '{oops');
    expect(new ScoreStore(file).top()).toEqual([]);
    const dirAsFile = path.dirname(file); // writing to a directory fails
    const store = new ScoreStore(dirAsFile);
    expect(store.add([{ name: 'a', score: 1, mode: 'classic' }])).toHaveLength(1);
    expect(error).toHaveBeenCalled();
  });
});
