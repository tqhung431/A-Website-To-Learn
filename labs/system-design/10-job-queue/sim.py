"""Given: workers taking jobs from a JobQueue, on a simulated clock.

  simulate(jobs=200, workers=10, visibility_timeout=30, heartbeat=False, crash_rate=0.0,
           poison=0, every=3.0) -> dict

Job i is sent at i * `every` seconds (about 83 % of the workers' capacity) and takes 5–45 s. A worker that finishes runs the job's effect, then deletes the
message. With heartbeat=True it calls change_visibility() every visibility_timeout / 3
seconds while working. With probability crash_rate a worker crashes partway through a job
(it never deletes it) and restarts at once. `poison` jobs crash every worker that takes them.
"""
import random

from jobqueue import JobQueue


class Clock:
    def __init__(self):
        self.now = 0.0

    def __call__(self):
        return self.now


def simulate(jobs=200, workers=10, visibility_timeout=30.0, heartbeat=False, crash_rate=0.0,
             poison=0, every=3.0, max_receives=5, seed=1, dt=0.1, limit=7200.0):
    rng = random.Random(seed)
    clock = Clock()
    q = JobQueue(visibility_timeout=visibility_timeout, max_receives=max_receives, clock=clock)
    for i in range(jobs):
        q.send({"job": i, "poison": i < poison}, delay=i * every)
    effects = {}  # job -> times its effect ran
    executions = stale_deletes = crashes = 0
    busy = [None] * workers  # (message, ends_at, crashes, next_beat)
    step = 0
    while (len(q) or any(busy)) and clock.now < limit:
        clock.now = step * dt
        step += 1
        for w in range(workers):
            job = busy[w]
            if job is None:
                got = q.receive(1)
                if not got:
                    continue
                m = got[0]
                executions += 1
                length = rng.uniform(5, 45)
                crash = m.body["poison"] or rng.random() < crash_rate
                busy[w] = (m, clock.now + (rng.uniform(0, length) if crash else length), crash,
                           clock.now + visibility_timeout / 3)
                continue
            m, ends_at, crash, next_beat = job
            if heartbeat and clock.now >= next_beat and clock.now < ends_at:
                q.change_visibility(m.receipt, visibility_timeout)
                busy[w] = (m, ends_at, crash, clock.now + visibility_timeout / 3)
            if clock.now >= ends_at:
                busy[w] = None
                if crash:
                    crashes += 1
                    continue
                effects[m.body["job"]] = effects.get(m.body["job"], 0) + 1
                if not q.delete(m.receipt):
                    stale_deletes += 1
    return {"done": len(effects), "executions": executions,
            "duplicates": sum(n - 1 for n in effects.values()), "stale_deletes": stale_deletes,
            "crashes": crashes, "dead": len(q.dead), "left": len(q), "seconds": round(clock.now)}
