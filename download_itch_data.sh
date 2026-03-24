#!/usr/bin/env bash
set -euo pipefail

DATA_DIR="services/replayer/data/itch"
FILE="01302020.NASDAQ_ITCH50"
URL="https://emi.nasdaq.com/ITCH/Nasdaq%20ITCH/${FILE}.gz"

mkdir -p "$DATA_DIR"

if [ -f "$DATA_DIR/$FILE" ]; then
    echo "ITCH data already exists at $DATA_DIR/$FILE"
    exit 0
fi

echo "Downloading $FILE.gz ..."
curl -o "$DATA_DIR/$FILE.gz" "$URL"

echo "Decompressing ..."
gunzip "$DATA_DIR/$FILE.gz"

echo "Done: $DATA_DIR/$FILE"
