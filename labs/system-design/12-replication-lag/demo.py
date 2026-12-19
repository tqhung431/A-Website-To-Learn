"""Given: 300 users on a site with one primary and three replicas (lag 50 ms, 200 ms, 3 s).

Each user updates their profile now and then and reads it (and a shared counter page) a
lot. We count reads where a user does not see their own last write, and reads where a
page shows an older version than that user saw before (time went backwards).
"""
import random

from replication import Primary, Replica, Router, Session


class Clock:
    now = 0.0

    def __call__(self):
        return self.now


def run(mode, users=300, seconds=60, seed=1):
    rng = random.Random(seed)
    clock = Clock()
    primary = Primary(clock)
    replicas = [Replica(primary, lag, f"r{i}", clock) for i, lag in enumerate((0.05, 0.2, 3.0))]
    router = Router(primary, replicas, random.Random(seed))
    sessions = [Session() for _ in range(users)]
    mine = [0] * users  # LSN of each user's last profile write
    seen = [{} for _ in range(users)]  # key -> highest version this user has seen
    own_stale = backwards = reads = 0
    for step in range(seconds * 100):  # 10 ms steps
        clock.now = step / 100
        if rng.random() < 0.5:
            router.write(Session(), "news", step)  # someone else updates a shared page
        for u in rng.sample(range(users), 10):
            s = sessions[u]
            if rng.random() < 0.1:
                mine[u] = router.write(s, f"profile:{u}", step)
                continue
            for key in (f"profile:{u}", "news"):
                _, version = router.read(s, key, mode)
                reads += 1
                if key == f"profile:{u}" and version < mine[u]:
                    own_stale += 1
                if version < seen[u].get(key, 0):
                    backwards += 1
                seen[u][key] = max(seen[u].get(key, 0), version)
    return own_stale, backwards, reads, router.reads["primary"]


print("mode               own write missing  went backwards  reads on primary")
for mode in Router.MODES:
    own, back, reads, on_primary = run(mode)
    print(f"{mode:18s} {100 * own / reads:15.2f} %  {100 * back / reads:12.2f} %  "
          f"{100 * on_primary / reads:14.1f} %")
