# Build stage: compile the C++ server
FROM debian:bookworm-slim AS build
RUN apt-get update && apt-get install -y --no-install-recommends g++ && rm -rf /var/lib/apt/lists/*
WORKDIR /app
COPY include include
COPY src src
RUN g++ -std=c++17 -O2 -Iinclude src/main.cpp -o bloodbank -pthread

# Run stage: small image with just the binary
FROM debian:bookworm-slim
WORKDIR /app
COPY --from=build /app/bloodbank .
# Built React app (served by the C++ server at "/")
COPY public ./public
# Render sets PORT automatically; the server reads it
EXPOSE 8080
CMD ["./bloodbank"]
