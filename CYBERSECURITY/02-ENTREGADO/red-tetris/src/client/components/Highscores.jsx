const Highscores = ({ scores }) => (
  <section className="highscores">
    <h2>High scores</h2>
    {scores.length === 0 ? (
      <p>No scores yet</p>
    ) : (
      <ol>
        {scores.map((s) => (
          <li key={`${s.date}-${s.name}`}>
            {s.name} - {s.score} ({s.mode})
          </li>
        ))}
      </ol>
    )}
  </section>
);

export default Highscores;
