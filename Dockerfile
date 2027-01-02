FROM python:3.12-alpine
WORKDIR /app
COPY observatory/server.py observatory/awards.py docs/achievements.html ./
COPY observatory/recover.py .
COPY docs/museum.html docs/genesis-card.png docs/index.html docs/analytics.html ./
COPY docs/install.html observatory/factory.py .
COPY docs/screenshots.html docs/guide.html docs/guide-icons.png ./
COPY docs/screenshots/ ./screenshots/
RUN chmod 0644 /app/museum.html /app/genesis-card.png /app/analytics.html /app/awards.py /app/achievements.html && chmod 0755 /app/screenshots && chmod 0644 /app/guide.html /app/guide-icons.png /app/screenshots.html /app/screenshots/*.png && chmod 0644 /app/guide.html /app/guide-icons.png /app/install.html /app/factory.py /app/server.py /app/recover.py /app/index.html && mkdir /data && chown 10001:10001 /data
COPY --chmod=0644 docs/adsense.html ./
USER 10001:10001
CMD ["python","-u","server.py"]
