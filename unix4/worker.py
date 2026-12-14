import json
import socket
import redis
import signal
import time

running = True
def stop(signum, frame):
    global running
    running = False

signal.signal(signal.SIGTERM, stop)
signal.signal(signal.SIGINT, stop)

db = redis.Redis(host="redis", decode_responses=True, socket_connect_timeout=3, socket_timeout=4)
worker = socket.gethostname()
try:
    while running:
        pipe = db.pipeline()
        try:
            result = db.blpop("tasks", timeout=1)
            if result is None:
                continue
            key, trace = json.loads(result[1])
            prefixes = []
            for i in range(1, len(trace) + 1):
                prefixes.append(" ".join(trace[:i]))
            pipe.rpush(key, json.dumps(prefixes))
            pipe.expire(key, 60)
            pipe.execute()
            print(f"{worker} | {key[-6:]} | {' '.join(trace)}")
        except redis.RedisError as error:
            print(f"Ошибка Redis: {error}")
            if running:
                time.sleep(1)
        finally:
            pipe.reset()
finally:
    db.close()

print(worker, "получил сигнал и закончил")