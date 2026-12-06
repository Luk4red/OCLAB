FROM ubuntu:24.04

RUN apt-get update && apt-get install -y util-linux && rm -rf /var/lib/apt/lists/*

WORKDIR /app

COPY worker.sh .

RUN chmod +x worker.sh

CMD ["./worker.sh"]