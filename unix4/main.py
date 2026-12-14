import json
import uuid
import redis
import time
import signal

running = True
def stop(signum, frame):
    global running
    running = False

signal.signal(signal.SIGTERM, stop)
signal.signal(signal.SIGINT, stop)

db = redis.Redis(host="redis", decode_responses=True, socket_connect_timeout=3, socket_timeout=4)

def check_stop():
    if not running:
        raise SystemExit("Менеджер остановлен из-за сигнала")

def build(traces):
    key = "результат: " + uuid.uuid4().hex
    pipe = db.pipeline()
    for trace in traces:
        check_stop()
        task = [key, trace]
        pipe.rpush("tasks", json.dumps(task))
    check_stop()
    pipe.execute()

    states = [""]
    finals = []
    for i in range(len(traces)):
        deadline = time.monotonic() + 10
        result = None
        while result is None:
            check_stop()
            if time.monotonic() >= deadline:
                raise SystemExit("Воркер не отвечает")
            result = db.blpop(key, timeout=1)
        check_stop()
        prefixes = json.loads(result[1])
        for prefix in prefixes:
            if prefix not in states:
                states.append(prefix)
        last = prefixes[-1]
        if last not in finals:
            finals.append(last)
    states.sort(key=count_events)
    return states, finals

def count_events(state):
    return len(state.split())

def print_table(states, finals, events):
    ids = {}
    for i in range(len(states)):
        ids[states[i]] = "q" + str(i)
    print("Состояние", end="\t")
    print("Конечное", end="\t")

    for event in events:
        print(event.ljust(10), end="")
    print()

    for state in states:
        print(ids[state].ljust(16), end="")
        if state in finals:
            print("да".ljust(16), end="")
        else:
            print("нет".ljust(16), end="")
        for event in events:
            if state == "":
                target = event
            else:
                target = state + " " + event
            if target in ids:
                print(ids[target].ljust(10), end="")
            else:
                print("-".ljust(10), end="")
        print()

file = open("traces.txt", "r", encoding="utf-8")
traces = []
events = []
for line in file:
    line = line.strip()
    if line == "":
        continue
    trace = line.split()
    traces.append(trace)

    for event in trace:
        if event not in events:
            events.append(event)
file.close()

if len(traces) == 0:
    print("Файл пустой")
    exit(1)
try:
    states, finals = build(traces)
    check_stop()
    print_table(states, finals, events)
except redis.RedisError as error:
    print("Ошибка редиски:", error)
finally:
    db.close()