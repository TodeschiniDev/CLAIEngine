# Conversation with the game, logs, replay

Proven in prototypes 1–2 (11/11/2026).

- Conversation: TCP localhost (127.0.0.1, port 7777; Claude's test game 7788 via `tools/game_test.py`), one line in, one out, one question per connection. Script error pauses the game and explains. Low.
- Fingerprint: one number summarizing the whole world (incl. Jolt state) to compare matches without dumping state. Low.
- Player inputs (≤ 8) go to a queue, apply next step; only inputs + level + seed decide the match. Multiplayer path (deferred), replay and robot path. One command per player per step. High.
- Every match recorded from start. Readable text replay: version, level fingerprint, inputs, world fingerprint every 60 steps, end. Replaying: "ok", "diverged between steps X and Y" or "level changed". Restoring a snapshot cuts the recording there. Med.
- Owner: saw something odd → `record_replay name`, gives Claude the name.
- In-memory log, last 1000 lines with step number; Lua writes `game.log`; query `log 5`. Not state. Low.
- Limits: log memory-only (lost on crash); held inputs per step make replays big (record changes only).
