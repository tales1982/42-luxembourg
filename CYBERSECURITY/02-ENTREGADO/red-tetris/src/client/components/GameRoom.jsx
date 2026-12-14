import { useCallback, useEffect } from 'react';
import { useDispatch, useSelector } from 'react-redux';
import { useParams } from 'react-router';
import { createBoard, hideLocked, renderBoard } from '../../shared/board.js';
import { MODES, getLevel, tickInterval } from '../../shared/engine.js';
import { useInterval } from '../hooks/useInterval.js';
import { useKeyboard } from '../hooks/useKeyboard.js';
import { modeSelected, selectGame, selectMe, selectOpponents } from '../store/gameSlice.js';
import { joinRoom, leaveRoom, playerAction, startGame } from '../store/thunks.js';
import Board from './Board.jsx';
import Highscores from './Highscores.jsx';
import Spectrum from './Spectrum.jsx';

const EMPTY_BOARD = createBoard();

const statusMessage = (game, me) => {
  if (game.roomStatus === 'finished') {
    if (game.winner === null) return 'Game over';
    return game.winner === game.playerName ? 'You win!' : `${game.winner} wins`;
  }
  if (game.engine?.status === 'lost') return 'You lost';
  if (game.roomStatus === 'waiting') return me?.isHost ? 'Press start when ready' : 'Waiting for the host...';
  return null;
};

const GameRoom = () => {
  const { room, player } = useParams();
  const dispatch = useDispatch();
  const game = useSelector(selectGame);
  const me = useSelector(selectMe);
  const opponents = useSelector(selectOpponents);

  useEffect(() => {
    dispatch(joinRoom(room, player));
    return () => dispatch(leaveRoom());
  }, [dispatch, room, player]);

  const playing = game.roomStatus === 'playing' && game.engine?.status === 'playing';
  const onAction = useCallback((action) => dispatch(playerAction(action)), [dispatch]);
  useInterval(() => onAction('tick'), playing ? tickInterval(game.mode, game.engine.lines) : null);
  useKeyboard(onAction, playing);

  const engine = game.engine;
  const board = engine && game.mode === 'invisible' && engine.status === 'playing' ? hideLocked(engine.board) : engine?.board;
  const cells = engine ? renderBoard(board, engine.piece) : EMPTY_BOARD;
  const canStart = me?.isHost && game.roomStatus !== 'playing';
  const message = statusMessage(game, me);

  return (
    <div className="room">
      <header className="room-header">
        <h1>Red Tetris</h1>
        <span>
          Room <strong>{room}</strong> - {player}
        </span>
      </header>
      {game.error && <div className="error">{game.error}</div>}
      <main className="room-main">
        <section className="player-area">
          <div className="stats" data-testid="stats">
            <span>Score <strong>{engine?.score ?? 0}</strong></span>
            <span>Lines <strong>{engine?.lines ?? 0}</strong></span>
            <span>Level <strong>{getLevel(engine?.lines ?? 0)}</strong></span>
            <span>Mode <strong>{game.mode}</strong></span>
          </div>
          <Board cells={cells} />
          {message && <div className="status">{message}</div>}
          {canStart && (
            <div className="controls">
              <select aria-label="Mode" value={game.mode} onChange={(e) => dispatch(modeSelected(e.target.value))}>
                {MODES.map((m) => (
                  <option key={m} value={m}>
                    {m}
                  </option>
                ))}
              </select>
              <button type="button" onClick={() => dispatch(startGame())}>
                {game.roomStatus === 'finished' ? 'Restart' : 'Start'}
              </button>
            </div>
          )}
        </section>
        <aside className="opponents">
          {opponents.map((p) => (
            <Spectrum key={p.id} player={p} />
          ))}
          <Highscores scores={game.highscores} />
        </aside>
      </main>
    </div>
  );
};

export default GameRoom;
