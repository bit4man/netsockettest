# syntax=docker/dockerfile:1
FROM fedora:latest AS build-env
WORKDIR /build
COPY server ./

FROM fedora:latest
WORKDIR /app
COPY --from=build-env /build/server ./server
EXPOSE 8888
ENTRYPOINT ["/app/server"]
CMD ["8888"]
