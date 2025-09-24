# syntax=docker/dockerfile:1
FROM debian:stable-slim
WORKDIR /app
RUN apt-get update && apt-get install -y gcc make && rm -rf /var/lib/apt/lists/*
COPY . .
RUN make
EXPOSE 8888
CMD ["/app/server"]
