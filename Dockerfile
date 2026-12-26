FROM alpine:3.21 AS build
RUN apk add --no-cache g++
WORKDIR /src
COPY cpp/src/server.cpp cpp/src/net.hpp cpp/src/sim.hpp cpp/src/json.hpp ./
RUN g++ -std=c++20 -O2 -Wall -Wextra -o /underlands-server server.cpp

FROM alpine:3.21
RUN apk add --no-cache libstdc++ && mkdir -p /app/web /data

COPY --from=build /underlands-server /app/underlands-server
COPY index.html rig.html /app/web/

WORKDIR /app

ENV HOST=0.0.0.0 \
    PORT=8123 \
    DATA=/data/world.json \
    WEB=/app/web

EXPOSE 8123
VOLUME ["/data"]
STOPSIGNAL SIGTERM

HEALTHCHECK --interval=30s --timeout=5s --start-period=5s --retries=3 \
  CMD wget -qO- "http://127.0.0.1:${PORT}/" >/dev/null || exit 1

CMD ["/app/underlands-server"]
