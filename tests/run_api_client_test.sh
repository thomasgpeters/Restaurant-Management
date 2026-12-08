#!/bin/sh
# Starts the mock ALS, runs the given test binary, stops the mock.
set -e
DIR=$(cd "$(dirname "$0")" && pwd)
PORT=5699
python3 "$DIR/mock_als.py" $PORT &
MOCK=$!
trap 'kill $MOCK 2>/dev/null' EXIT
sleep 1
"$1" "http://127.0.0.1:$PORT"
