FROM gcc:13
WORKDIR /app
COPY build.sh ./
COPY src ./src
COPY web ./web
RUN chmod +x build.sh && ./build.sh /app/build server
ENV PORT=8080
EXPOSE 8080
CMD ["/app/build/chkobba_server", "--bind", "0.0.0.0", "--web", "/app/web"]
