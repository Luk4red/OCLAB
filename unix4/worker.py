import json
import socket
import redis

db = redis.Redis(host="redis", decode_responses=True)
worker = socket.gethostname()
while True:
    pipe = db.pipeline()
    try:
        a, task = db.blpop("tasks")
        key, trace = json.loads(task)
        prefixes = []
        for i in range(1, len(trace) + 1):
            prefixes.append(" ".join(trace[:i]))
        pipe.rpush(key, json.dumps(prefixes))
        pipe.expire(key, 60)
        pipe.execute()
        print(f"{worker} | {key[-6:]} | {' '.join(trace)}")
    except redis.RedisError as error:
        print(f"Ошибка Redis: {error}")
        time.sleep(1)
    finally:
        pipe.reset()