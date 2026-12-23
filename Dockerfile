FROM python:3.12-alpine
WORKDIR /app
COPY observatory/server.py .
COPY observatory/recover.py .
COPY docs/index.html .
RUN chmod 0644 /app/server.py /app/recover.py /app/index.html && mkdir /data && chown 10001:10001 /data
USER 10001:10001
CMD ["python","-u","server.py"]
