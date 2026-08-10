#!/bin/bash
set -u

#Create logs directory and reward a 0
mkdir -p /logs/verifier
echo "0" > /logs/verifier/reward.txt

# Install verifier-only dependencies from the image's offline wheel cache.
if ! python -m pip install --no-index --find-links /opt/verifier-wheels \
    pytest==8.4.1 pytest-json-ctrf==0.3.5; then
    echo "Verifier dependency installation failed" >&2
    exit 1
fi

# Use Pytest to run and log tests otherwise fail and exit with code 1
if pytest -q /tests/test_outputs.py; then
    echo "1" > /logs/verifier/reward.txt
    exit 0
else
    echo "Verifier tests failed" >&2
    exit 1
fi
