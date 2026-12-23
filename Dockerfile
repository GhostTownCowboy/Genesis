FROM python:3.12-alpine
WORKDIR /app
COPY observatory/server.py .
COPY observatory/recover.py .
COPY docs/index.html .
COPY docs/install.html observatory/factory.py .
COPY docs/screenshots.html .
COPY docs/screenshots/ ./screenshots/
RUN chmod 0755 /app/screenshots && chmod 0644 /app/screenshots.html /app/screenshots/*.png && chmod 0644 /app/install.html /app/factory.py /app/server.py /app/recover.py /app/index.html && mkdir /data && chown 10001:10001 /data
USER 10001:10001
CMD ["python","-u","server.py"]
